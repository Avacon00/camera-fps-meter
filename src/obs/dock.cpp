// Dock "Camera FPS Meter" nach design/Dock.dc.html: Status mit Symbol, neue Bilder pro Sekunde, Soll/Geliefert/Neu,
// Streifen der letzten Sekunde, Verlauf, Hinweis, Soll-Wahl und Aufzeichnung.
// Farben und Maße nach DESIGN.md (ruhig, matt, keine Verläufe, keine Leuchteffekte). Akzentfarben nur in Symbolen
// und Formen, nie als Textfarbe.
// SPDX-License-Identifier: GPL-2.0-or-later
#include "dock.h"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

#include <algorithm>
#include <cmath>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

#include <QApplication>
#include <QComboBox>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QDateTime>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QAbstractItemView>
#include <QStyle>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <QBoxLayout>
#include <QWidget>

#include "assessment.hpp"
#include "camera_controls.hpp"
#include "meter_registry.hpp"

namespace {

constexpr const char *kDockId = "camera-fps-meter-dock";
constexpr int kTickMs = 250;
constexpr size_t kHistoryPoints = 120; // 30 Sekunden bei 4 Werten pro Sekunde

struct Tokens {
	QColor canvas, surface, subtle, border, text, muted, primary, secondary, info, danger;
};

Tokens tokens_for(const QWidget *w)
{
	const bool dark = w->palette().color(QPalette::Window).lightness() < 128;
	if (dark)
		return {"#1A1B1E", "#222428", "#2B2E34", "#343840", "#EAE7E1",
			"#9A9892", "#8FB39E", "#D9A08B", "#93AECB", "#D68888"};
	return {"#F7F5F0", "#FDFCF9", "#EFECE4", "#E2DDD3", "#2B2A27",
		"#6E6A63", "#6B8E7B", "#C98A75", "#7895B2", "#C46D6D"};
}

QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

QColor level_color(const Tokens &t, cfm::Level l)
{
	switch (l) {
	case cfm::Level::Good:
		return t.primary;
	case cfm::Level::Warn:
		return t.secondary;
	case cfm::Level::Bad:
	case cfm::Level::NoSignal:
		return t.danger;
	case cfm::Level::Unsure:
	case cfm::Level::Unknown:
		break;
	}
	return t.muted;
}

int auto_target_fps()
{
	struct obs_video_info ovi;
	if (obs_get_video_info(&ovi) && ovi.fps_den > 0)
		return static_cast<int>(std::lround(static_cast<double>(ovi.fps_num) / ovi.fps_den));
	return 60;
}

QFrame *rule(QWidget *parent)
{
	auto *f = new QFrame(parent);
	f->setObjectName("cfmRule");
	f->setFixedHeight(1);
	return f;
}

// Symbol für den Zustand (Formen aus Lucide: Kreis mit Haken, Dreieck, Achteck, Fragezeichen), Strichstärke 1,75.
class StatusIcon : public QWidget {
public:
	explicit StatusIcon(QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(20, 20); }

	void set_level(cfm::Level l)
	{
		if (l != level_) {
			level_ = l;
			update();
		}
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		const Tokens t = tokens_for(this);
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.scale(width() / 24.0, height() / 24.0);
		QPen pen(level_color(t, level_), 1.75);
		pen.setJoinStyle(Qt::RoundJoin);
		pen.setCapStyle(Qt::RoundCap);
		p.setPen(pen);
		p.setBrush(Qt::NoBrush);
		switch (level_) {
		case cfm::Level::Good: {
			p.drawEllipse(QPointF(12, 12), 10, 10);
			QPolygonF check;
			check << QPointF(16, 9) << QPointF(10.5, 14.5) << QPointF(8, 12);
			p.drawPolyline(check);
			break;
		}
		case cfm::Level::Warn: {
			QPolygonF tri;
			tri << QPointF(12, 4) << QPointF(21.7, 18) << QPointF(20, 21) << QPointF(4, 21)
			    << QPointF(2.3, 18);
			p.drawPolygon(tri);
			p.drawLine(QPointF(12, 9), QPointF(12, 13));
			p.drawPoint(QPointF(12, 17));
			break;
		}
		case cfm::Level::Bad:
		case cfm::Level::NoSignal: {
			QPolygonF oct;
			oct << QPointF(8.7, 2) << QPointF(15.3, 2) << QPointF(22, 8.7) << QPointF(22, 15.3)
			    << QPointF(15.3, 22) << QPointF(8.7, 22) << QPointF(2, 15.3) << QPointF(2, 8.7);
			p.drawPolygon(oct);
			p.drawLine(QPointF(12, 8), QPointF(12, 12));
			p.drawPoint(QPointF(12, 16));
			break;
		}
		case cfm::Level::Unsure:
		case cfm::Level::Unknown: {
			p.drawEllipse(QPointF(12, 12), 10, 10);
			QPainterPath q;
			q.moveTo(9, 9.5);
			q.cubicTo(9, 6.5, 15, 6.5, 15, 9.5);
			q.cubicTo(15, 11.5, 13, 11.5, 12, 13);
			p.drawPath(q);
			p.drawPoint(QPointF(12, 17));
			break;
		}
		}
	}

private:
	cfm::Level level_ = cfm::Level::Unknown;
};

// Streifen der letzten Sekunde, ein Strich pro Takt: hoch = neu, kurz = Wiederholung, Umriss = Lücke.
class StripWidget : public QWidget {
public:
	explicit StripWidget(QWidget *parent = nullptr) : QWidget(parent)
	{
		setFixedHeight(30);
		setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	}

	void set_data(const std::vector<cfm::FrameMeter::Slot> &bars, cfm::Level level)
	{
		bars_ = bars;
		level_ = level;
		update();
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		if (bars_.empty())
			return;
		using Slot = cfm::FrameMeter::Slot;
		const Tokens t = tokens_for(this);
		QPainter p(this);
		const QColor accent = level_color(t, level_);
		const double pitch = (width() - 2.0) / double(bars_.size());
		const double bar = std::max(1.5, pitch * 0.66);
		for (size_t i = 0; i < bars_.size(); i++) {
			const double x = 1.0 + pitch * double(i);
			switch (bars_[i]) {
			case Slot::New:
				p.setPen(Qt::NoPen);
				p.setBrush(level_ == cfm::Level::Good ? t.primary : t.muted);
				p.drawRect(QRectF(x, 2, bar, 26));
				break;
			case Slot::Repeat:
				p.setPen(Qt::NoPen);
				p.setBrush(accent);
				p.drawRect(QRectF(x, 16, bar, 12));
				break;
			case Slot::Gap:
				p.setPen(QPen(accent, 1));
				p.setBrush(Qt::NoBrush);
				p.drawRect(QRectF(x + 0.5, 2.5, bar - 1, 25));
				break;
			case Slot::Unknown:
				p.setPen(Qt::NoPen);
				p.setBrush(t.border);
				p.drawRect(QRectF(x, 8, bar, 18));
				break;
			}
		}
	}

private:
	std::vector<cfm::FrameMeter::Slot> bars_;
	cfm::Level level_ = cfm::Level::Unknown;
};

// Verlauf der letzten 30 Sekunden mit gestrichelter Soll-Linie.
class HistoryWidget : public QWidget {
public:
	explicit HistoryWidget(QWidget *parent = nullptr) : QWidget(parent)
	{
		setFixedHeight(74);
		setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	}

	void set_data(const std::deque<double> &h, int target)
	{
		history_ = h;
		target_ = target;
		update();
	}

	double y_max() const
	{
		double ymax = std::max(60.0, static_cast<double>(target_));
		for (double v : history_)
			ymax = std::max(ymax, v);
		return std::ceil(ymax / 10.0) * 10.0;
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		const Tokens t = tokens_for(this);
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing, true);
		const QRectF area(0, 6, width(), height() - 12);
		const double ymax = y_max();
		auto y_of = [&](double v) {
			return area.bottom() - area.height() * std::min(v, ymax) / ymax;
		};

		p.setPen(QPen(t.border, 1));
		p.drawLine(QPointF(area.left(), area.bottom()), QPointF(area.right(), area.bottom()));
		if (target_ > 0) {
			QPen dash(t.muted, 1, Qt::CustomDashLine);
			dash.setDashPattern({4, 4});
			p.setPen(dash);
			p.setOpacity(0.6);
			p.drawLine(QPointF(area.left(), y_of(target_)), QPointF(area.right(), y_of(target_)));
			p.setOpacity(1.0);
		}
		if (history_.size() < 2)
			return;
		const double step = area.width() / double(kHistoryPoints - 1);
		const double x0 = area.right() - step * double(history_.size() - 1);
		QPainterPath path;
		for (size_t i = 0; i < history_.size(); i++) {
			const QPointF pt(x0 + step * double(i), y_of(history_[i]));
			if (i == 0)
				path.moveTo(pt);
			else
				path.lineTo(pt);
		}
		QPen pen(t.info, 1.75);
		pen.setJoinStyle(Qt::RoundJoin);
		pen.setCapStyle(Qt::RoundCap);
		p.setPen(pen);
		p.setBrush(Qt::NoBrush);
		p.drawPath(path);
	}

private:
	std::deque<double> history_;
	int target_ = 0;
};

class CameraFpsDock : public QWidget {
public:
	CameraFpsDock() : QWidget(nullptr)
	{
		setObjectName("cfmRoot");
		auto *outer = new QVBoxLayout(this);
		outer->setContentsMargins(0, 0, 0, 0);
		auto *scroll = new QScrollArea(this);
		scroll_ = scroll;
		scroll->setWidgetResizable(true);
		scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		frame_ = new QFrame(this);
		frame_->setObjectName("cfmFrame");
		auto *frame_layout = new QVBoxLayout(frame_);
		frame_layout->setContentsMargins(3, 3, 3, 3);
		frame_layout->addWidget(scroll);
		outer->addWidget(frame_);
		auto *content = new QWidget(scroll);
		content->setObjectName("cfmContent");
		scroll->setWidget(content);

		auto *root = new QVBoxLayout(content);
		root->setContentsMargins(14, 14, 14, 14);
		root->setSpacing(12);

		// Kopf: Quelle und Format
		combo_ = new QComboBox(content);
		combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		combo_->setMinimumContentsLength(8);
		root->addWidget(combo_);
		auto *head = new QHBoxLayout();
		title_ = new QLabel(text("DockTitle"), content);
		title_->setObjectName("cfmTitle");
		badge_ = new QLabel("", content);
		badge_->setObjectName("cfmBadge");
		head->addWidget(title_);
		head->addStretch(1);
		head->addWidget(badge_);
		root->addLayout(head);

		// Einbruch-Meldung (bleibt stehen, bis sie weggeklickt wird)
		banner_ = new QFrame(content);
		banner_->setObjectName("cfmBanner");
		auto *banner_row = new QHBoxLayout(banner_);
		banner_row->setContentsMargins(10, 8, 6, 8);
		banner_text_ = new QLabel("", banner_);
		banner_text_->setWordWrap(true);
		banner_text_->setObjectName("cfmBannerText");
		auto *banner_close = new QPushButton("✕", banner_);
		banner_close->setObjectName("cfmBannerClose");
		banner_close->setFixedSize(24, 24);
		banner_close->setToolTip(text("BannerClose"));
		QObject::connect(banner_close, &QPushButton::clicked, this, [this]() { banner_->setVisible(false); });
		banner_row->addWidget(banner_text_, 1);
		banner_row->addWidget(banner_close, 0, Qt::AlignTop);
		banner_->setVisible(false);
		root->addWidget(banner_);

		// Status
		auto *status_row = new QHBoxLayout();
		status_row->setSpacing(10);
		icon_ = new StatusIcon(content);
		status_ = new QLabel("", content);
		status_->setObjectName("cfmStatus");
		status_->setWordWrap(true);
		status_row->addWidget(icon_, 0, Qt::AlignTop);
		status_row->addWidget(status_, 1);
		root->addLayout(status_row);

		// Große Zahl
		auto *big_row = new QHBoxLayout();
		big_row->setSpacing(12);
		big_ = new QLabel("–", content);
		big_->setObjectName("cfmBig");
		big_caption_ = new QLabel(text("BigCaption"), content);
		big_caption_->setProperty("muted", true);
		big_row->addWidget(big_);
		big_row->addWidget(big_caption_, 1, Qt::AlignBottom);
		root->addLayout(big_row);

		// Zahlen
		root->addWidget(rule(content));
		target_value_ = add_row(root, content, text("RowTarget"));
		delivered_value_ = add_row(root, content, text("RowDelivered"));
		new_value_ = add_row(root, content, text("RowNew"));

		// Streifen
		root->addWidget(rule(content));
		strip_title_ = make_muted(text("StripTitle"), content);
		root->addWidget(strip_title_);
		strip_ = new StripWidget(content);
		root->addWidget(strip_);
		strip_legend_ = make_muted(text("StripLegend"), content);
		root->addWidget(strip_legend_);

		// Verlauf
		root->addWidget(rule(content));
		history_title_ = make_muted(text("Last30"), content);
		root->addWidget(history_title_);
		history_ = new HistoryWidget(content);
		root->addWidget(history_);

		// Hinweis
		root->addWidget(rule(content));
		hint_title_ = new QLabel("", content);
		hint_title_->setObjectName("cfmHintTitle");
		hint_title_->setWordWrap(true);
		hint_text_ = make_muted("", content);
		root->addWidget(hint_title_);
		root->addWidget(hint_text_);

		// Kamera-Automatik
		auto_rule_ = rule(content);
		root->addWidget(auto_rule_);
		auto_title_ = make_muted(text("AutoTitle"), content);
		root->addWidget(auto_title_);
		auto_box_ = new QWidget(content);
		auto *auto_layout = new QVBoxLayout(auto_box_);
		auto_layout->setContentsMargins(0, 0, 0, 0);
		auto_layout->setSpacing(6);
		auto_focus_ = add_row(auto_layout, auto_box_, text("AutoFocus"));
		auto_exposure_ = add_row(auto_layout, auto_box_, text("AutoExposure"));
		auto_wb_ = add_row(auto_layout, auto_box_, text("AutoWhiteBalance"));
		root->addWidget(auto_box_);
		auto_hint_ = make_muted(text("AutoHint"), content);
		root->addWidget(auto_hint_);
		for (QWidget *w : std::initializer_list<QWidget *>{auto_rule_, auto_title_, auto_box_, auto_hint_})
			w->setVisible(false);

		// Bedienung
		root->addWidget(rule(content));
		auto *target_row = new QHBoxLayout();
		target_row->addWidget(make_muted(text("TargetOption"), content), 1);
		target_combo_ = new QComboBox(content);
		target_combo_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		target_combo_->setMinimumContentsLength(8);
		target_combo_->addItem(text("TargetAutoShort"), 0);
		for (int fps : {24, 25, 30, 48, 50, 60, 120})
			target_combo_->addItem(QString::number(fps), fps);
		target_row->addWidget(target_combo_);
		root->addLayout(target_row);
		QObject::connect(target_combo_, &QComboBox::activated, this,
				 [this](int i) { set_target(target_combo_->itemData(i).toInt()); });
		adopt_button_ = new QPushButton(text("AdoptTarget"), content);
		adopt_button_->setToolTip(text("AdoptTargetTip"));
		adopt_button_->setEnabled(false);
		QObject::connect(adopt_button_, &QPushButton::clicked, this, [this]() { adopt_target(); });
		root->addWidget(adopt_button_);

		measure_button_ = new QPushButton(text("MeasureOff"), content);
		measure_button_->setToolTip(text("MeasureTip"));
		measure_button_->setEnabled(false);
		QObject::connect(measure_button_, &QPushButton::clicked, this, [this]() { toggle_measuring(); });
		root->addWidget(measure_button_);

		record_button_ = new QPushButton(text("RecordStart"), content);
		record_button_->setEnabled(false);
		QObject::connect(record_button_, &QPushButton::clicked, this, [this]() { toggle_recording(); });
		root->addWidget(record_button_);
		record_info_ = make_muted("", content);
		record_info_->setTextInteractionFlags(Qt::TextSelectableByMouse);
		root->addWidget(record_info_);
		root->addStretch(1);

		setMinimumWidth(220);
		apply_style();
		show_empty();

		auto *timer = new QTimer(this);
		QObject::connect(timer, &QTimer::timeout, this, [this]() { tick(); });
		timer->start(kTickMs);
	}

private:
	QComboBox *combo_ = nullptr, *target_combo_ = nullptr;
	QLabel *title_ = nullptr, *badge_ = nullptr, *status_ = nullptr, *big_ = nullptr, *big_caption_ = nullptr;
	QLabel *target_value_ = nullptr, *delivered_value_ = nullptr, *new_value_ = nullptr;
	QLabel *strip_title_ = nullptr, *strip_legend_ = nullptr, *history_title_ = nullptr;
	QLabel *hint_title_ = nullptr, *hint_text_ = nullptr, *record_info_ = nullptr;
	QScrollArea *scroll_ = nullptr;
	QFrame *frame_ = nullptr;
	QFrame *banner_ = nullptr, *auto_rule_ = nullptr;
	QLabel *banner_text_ = nullptr, *auto_title_ = nullptr, *auto_focus_ = nullptr, *auto_exposure_ = nullptr,
	       *auto_wb_ = nullptr, *auto_hint_ = nullptr;
	QWidget *auto_box_ = nullptr;
	CameraControls controls_;
	CameraControlsPoller poller_;
	cfm::Level shown_level_ = cfm::Level::Unknown;
	StatusIcon *icon_ = nullptr;
	StripWidget *strip_ = nullptr;
	HistoryWidget *history_ = nullptr;
	QPushButton *record_button_ = nullptr, *adopt_button_ = nullptr, *measure_button_ = nullptr;

	std::vector<SharedMeterPtr> meters_;
	std::string list_signature_;
	SharedMeterPtr current_;
	const SharedMeter *selected_ = nullptr;
	std::deque<double> history_values_;
	cfm::LevelHold hold_;
	double last_new_fps_ = 0.0;
	bool record_error_ = false;

	QLabel *make_muted(const QString &s, QWidget *parent)
	{
		auto *l = new QLabel(s, parent);
		l->setProperty("muted", true);
		l->setWordWrap(true);
		return l;
	}

	QLabel *add_row(QBoxLayout *root, QWidget *parent, const QString &label)
	{
		auto *row = new QHBoxLayout();
		auto *l = make_muted(label, parent);
		auto *v = new QLabel("–", parent);
		v->setObjectName("cfmMono");
		row->addWidget(l, 1);
		row->addWidget(v);
		root->addLayout(row);
		return v;
	}

	void apply_style()
	{
		const Tokens t = tokens_for(this);
		setStyleSheet(
			QString("#cfmRoot, #cfmContent { background: %1; }"
				"QScrollArea { background: %1; border: none; }"
				"QFrame#cfmFrame { border: 3px solid transparent; }"
				"QFrame#cfmFrame[alert=\"warn\"] { border: 3px solid %6; }"
				"QFrame#cfmFrame[alert=\"bad\"] { border: 3px solid %7; }"
				"QFrame#cfmBanner { background: %4; border: 1px solid %7; border-radius: 6px; }"
				"QPushButton#cfmBannerClose { background: transparent; border: none; padding: 0; color: %3; }"
				"QLabel { color: %2; background: transparent; }"
				"QLabel[muted=\"true\"] { color: %3; font-size: 12px; }"
				"QLabel#cfmTitle { font-size: 14px; font-weight: 600; }"
				"QLabel#cfmStatus { font-size: 14px; font-weight: 600; }"
				"QLabel#cfmHintTitle { font-size: 13px; font-weight: 600; }"
				"QLabel#cfmBadge { color: %3; background: %4; border: 1px solid %5; border-radius: 10px; padding: 2px 10px; font-size: 12px; font-weight: 500; }"
				"QLabel#cfmBig { font-family: 'JetBrains Mono', 'IBM Plex Mono', monospace; font-size: 56px; font-weight: 600; }"
				"QLabel#cfmMono { font-family: 'JetBrains Mono', 'IBM Plex Mono', monospace; font-size: 13px; }"
				"QFrame#cfmRule { background: %5; border: none; }"
				"QComboBox { background: %4; color: %2; border: 1px solid %5; border-radius: 6px; padding: 4px 8px; }"
				"QComboBox QAbstractItemView { background: %1; color: %2; border: 1px solid %5; }"
				"QPushButton { background: %4; color: %2; border: 1px solid %5; border-radius: 6px; padding: 8px 12px; font-size: 13px; font-weight: 500; }"
				"QPushButton:disabled { color: %3; }")
				.arg(t.surface.name(), t.text.name(), t.muted.name(), t.subtle.name(), t.border.name(),
				     t.secondary.name())
				.arg(t.danger.name()));
		for (QLabel *l :
		     {big_caption_, strip_title_, strip_legend_, history_title_, hint_text_, record_info_}) {
			l->style()->unpolish(l);
			l->style()->polish(l);
		}
	}

	void set_target(int fps)
	{
		if (!current_)
			return;
		std::function<void(int)> persist;
		{
			std::lock_guard<std::mutex> g(current_->lock);
			current_->target_fps = fps;
			persist = current_->persist_target;
		}
		if (persist)
			persist(fps);
	}

	void adopt_target()
	{
		if (last_new_fps_ > 0.0)
			set_target(cfm::nearest_standard_fps(last_new_fps_));
	}

	void toggle_measuring()
	{
		if (!current_)
			return;
		const bool on = !current_->measuring;
		current_->measuring = on;
		std::function<void(bool)> persist;
		{
			std::lock_guard<std::mutex> g(current_->lock);
			persist = current_->persist_measuring;
		}
		if (persist)
			persist(on);
	}

	void show_paused()
	{
		poller_.set_device("");
		hold_.reset();
		banner_->setVisible(false);
		shown_level_ = cfm::Level::Unknown;
		controls_ = CameraControls();
		show_controls(cfm::Level::Unknown);
		adopt_button_->setEnabled(false);
		record_button_->setEnabled(false);
		icon_->set_level(cfm::Level::Unknown);
		status_->setText(text("StatusPaused"));
		big_->setText("–");
		target_value_->setText("–");
		delivered_value_->setText("–");
		new_value_->setText("–");
		strip_->set_data({}, cfm::Level::Unknown);
		history_values_.clear();
		history_->set_data(history_values_, 0);
		history_title_->setText(text("Last30").arg(static_cast<int>(history_->y_max())));
		hint_title_->setText(text("StatusPaused"));
		hint_text_->setText(text("PausedText"));
		const char *alert = "";
		frame_->setProperty("alert", alert);
		frame_->style()->unpolish(frame_);
		frame_->style()->polish(frame_);
		measure_button_->setText(text("MeasureOn"));
		measure_button_->setEnabled(true);
	}

	void toggle_recording()
	{
		if (!current_)
			return;
		std::lock_guard<std::mutex> g(current_->lock);
		if (current_->recording()) {
			current_->stop_recording();
			return;
		}
		char *dir = obs_module_config_path("recordings");
		if (!dir) {
			record_error_ = true;
			return;
		}
		os_mkdirs(dir);
		record_error_ = !current_->start_recording(dir);
		bfree(dir);
	}

	void show_empty()
	{
		poller_.set_device("");
		current_.reset();
		hold_.reset();
		record_button_->setEnabled(false);
		measure_button_->setEnabled(false);
		measure_button_->setText(text("MeasureOff"));
		record_button_->setText(text("RecordStart"));
		record_info_->setText("");
		adopt_button_->setEnabled(false);
		badge_->setVisible(false);
		banner_->setVisible(false);
		shown_level_ = cfm::Level::Unknown;
		controls_ = CameraControls();
		show_controls(cfm::Level::Unknown);
		icon_->set_level(cfm::Level::Unknown);
		status_->setText(text("NoFilterTitle"));
		big_->setText("–");
		target_value_->setText("–");
		delivered_value_->setText("–");
		new_value_->setText("–");
		strip_->set_data({}, cfm::Level::Unknown);
		hint_title_->setText(text("NoFilterTitle"));
		hint_text_->setText(text("NoFilter"));
		history_values_.clear();
		history_->set_data(history_values_, 0);
		history_title_->setText(text("Last30").arg(static_cast<int>(history_->y_max())));
	}

	void refresh_combo(const std::vector<SharedMeterPtr> &list)
	{
		std::string signature;
		for (const SharedMeterPtr &m : list) {
			std::lock_guard<std::mutex> g(m->lock);
			signature += std::to_string(reinterpret_cast<uintptr_t>(m.get())) + ":" + m->name + ";";
		}
		if (signature == list_signature_)
			return;
		list_signature_ = signature;
		const bool block = combo_->blockSignals(true);
		combo_->clear();
		int select = -1;
		for (size_t i = 0; i < list.size(); i++) {
			std::string name;
			{
				std::lock_guard<std::mutex> g(list[i]->lock);
				name = list[i]->name;
			}
			combo_->addItem(name.empty() ? text("UnnamedSource") : QString::fromStdString(name));
			if (list[i].get() == selected_)
				select = static_cast<int>(i);
		}
		if (select < 0 && !list.empty())
			select = 0;
		combo_->setCurrentIndex(select);
		combo_->blockSignals(block);
	}

	void tick()
	{
		meters_ = registry_list();
		refresh_combo(meters_);
		combo_->setVisible(meters_.size() > 1);
		if (meters_.empty()) {
			selected_ = nullptr;
			show_empty();
			return;
		}
		int idx = std::max(0, combo_->currentIndex());
		if (static_cast<size_t>(idx) >= meters_.size())
			idx = 0;
		const SharedMeterPtr &m = meters_[static_cast<size_t>(idx)];
		if (selected_ != m.get()) {
			selected_ = m.get();
			history_values_.clear();
			hold_.reset();
		}
		current_ = m;
		if (!m->measuring) {
			show_paused();
			return;
		}
		measure_button_->setText(text("MeasureOff"));
		measure_button_->setEnabled(true);

		cfm::Snapshot s;
		std::vector<cfm::FrameMeter::Slot> bars;
		std::string format, rec_path, device;
		int target_setting = 0;
		bool recording = false;
		const int64_t now = static_cast<int64_t>(os_gettime_ns());
		const int auto_fps = auto_target_fps();
		{
			std::lock_guard<std::mutex> g(m->lock);
			s = m->meter.snapshot(now);
			// ein Strich pro Takt des Soll (50 Striche bei Soll 50), in vernünftigen Grenzen
			const int tick_target = m->target_fps > 0 ? m->target_fps : auto_fps;
			bars = m->meter.strip(now, static_cast<size_t>(std::clamp(tick_target, 24, 120)));
			format = m->format;
			target_setting = m->target_fps;
			recording = m->recording();
			rec_path = m->rec.frames_path;
			device = m->device;
		}
		const int target = target_setting > 0 ? target_setting : auto_fps;
		const cfm::Level level = hold_.update(now, cfm::classify(s, target));
		const cfm::Hint hint = cfm::make_hint(s, target, level);
		show(s, bars, level, hint, target, format);
		update_alert(level, s, target);
		poller_.set_device(device);
		controls_ = poller_.latest();
		show_controls(level);

		// Bedienung
		const bool measuring = level == cfm::Level::Good || level == cfm::Level::Warn ||
				       level == cfm::Level::Bad;
		adopt_button_->setEnabled(measuring);
		last_new_fps_ = measuring ? s.new_fps : 0.0;
		{
			const int want = target_combo_->findData(target_setting);
			if (want >= 0 && target_combo_->currentIndex() != want && !target_combo_->view()->isVisible())
				target_combo_->setCurrentIndex(want);
		}
		record_button_->setEnabled(true);
		record_button_->setText(text(recording ? "RecordStop" : "RecordStart"));
		if (recording)
			record_info_->setText(text("RecordingTo").arg(QString::fromStdString(rec_path)));
		else if (record_error_)
			record_info_->setText(text("RecordFailed"));
		else
			record_info_->setText("");
	}

	// Einbruch: Rahmen einfärben; beim Wechsel von „in Ordnung“ nach „darunter“ eine Meldung, die stehen bleibt.
	void update_alert(cfm::Level level, const cfm::Snapshot &s, int target)
	{
		const bool low = level == cfm::Level::Warn || level == cfm::Level::Bad;
		const bool was_low = shown_level_ == cfm::Level::Warn || shown_level_ == cfm::Level::Bad;
		if (low && !was_low && shown_level_ != cfm::Level::Unknown) {
			banner_text_->setText(text("BannerText")
						      .arg(QDateTime::currentDateTime().toString("HH:mm:ss"))
						      .arg(std::lround(s.new_fps))
						      .arg(target));
			banner_->setVisible(true);
		}
		shown_level_ = level;
		const char *alert = level == cfm::Level::Bad ? "bad" : level == cfm::Level::Warn ? "warn" : "";
		if (frame_->property("alert").toString() != alert) {
			frame_->setProperty("alert", alert);
			frame_->style()->unpolish(frame_);
			frame_->style()->polish(frame_);
		}
	}

	void show_controls(cfm::Level level)
	{
		const bool known = controls_.any_known();
		const bool low = level == cfm::Level::Warn || level == cfm::Level::Bad;
		for (QWidget *w : std::initializer_list<QWidget *>{auto_rule_, auto_title_, auto_box_})
			w->setVisible(known);
		auto_hint_->setVisible(known && controls_.any_auto() && low);
		auto name = [](CtrlState c) {
			switch (c) {
			case CtrlState::Manual:
				return text("AutoManual");
			case CtrlState::Auto:
				return text("AutoAutomatic");
			case CtrlState::Unknown:
				break;
			}
			return QString("–");
		};
		auto_focus_->setText(name(controls_.focus));
		auto_exposure_->setText(name(controls_.exposure));
		auto_wb_->setText(name(controls_.white_balance));
	}

	void show(const cfm::Snapshot &s, const std::vector<cfm::FrameMeter::Slot> &bars, cfm::Level level,
		  const cfm::Hint &hint, int target, const std::string &format)
	{
		const bool no_data = s.signal_lost || level == cfm::Level::Unknown;
		badge_->setVisible(!format.empty());
		badge_->setText(QString::fromStdString(format));
		icon_->set_level(level);

		const char *status_key = "StatusMeasuring";
		switch (level) {
		case cfm::Level::Good:
			status_key = "StatusGood";
			break;
		case cfm::Level::Warn:
			status_key = "StatusWarn";
			break;
		case cfm::Level::Bad:
			status_key = "StatusBad";
			break;
		case cfm::Level::NoSignal:
			status_key = "StatusNoSignal";
			break;
		case cfm::Level::Unsure:
			status_key = "StatusUnsure";
			break;
		case cfm::Level::Unknown:
			break;
		}
		status_->setText(text(status_key));

		QString neu = "–", big = "–";
		if (!no_data) {
			if (level == cfm::Level::Unsure) {
				neu = QString("%1–%2").arg(std::lround(s.new_fps_low)).arg(std::lround(s.new_fps_high));
				big = "?";
			} else {
				neu = QString::number(std::lround(s.new_fps));
				big = neu;
			}
		}
		big_->setText(big);
		target_value_->setText(QString::number(target));
		delivered_value_->setText(no_data ? "–" : QString::number(std::lround(s.delivered_fps)));
		new_value_->setText(neu);

		strip_->set_data(s.signal_lost ? std::vector<cfm::FrameMeter::Slot>() : bars, level);

		// Verlauf: neue Bilder; bei unsicherer Messung keine Zahl zeichnen, bei Signalverlust 0
		if (s.signal_lost)
			history_values_.push_back(0.0);
		else if (!no_data && level != cfm::Level::Unsure)
			history_values_.push_back(s.new_fps);
		while (history_values_.size() > kHistoryPoints)
			history_values_.pop_front();
		history_->set_data(history_values_, target);
		history_title_->setText(text("Last30").arg(static_cast<int>(history_->y_max())));

		QString title, body;
		switch (hint.kind) {
		case cfm::HintKind::Measuring:
			title = text("HintMeasuringTitle");
			body = text("HintMeasuringText");
			break;
		case cfm::HintKind::NoSignal:
			title = text("HintNoSignalTitle");
			body = text("HintNoSignalText");
			break;
		case cfm::HintKind::AllGood:
			title = text("HintGoodTitle");
			body = text("HintGoodText");
			break;
		case cfm::HintKind::ExposureTooLong: {
			const double frame_ms = 1000.0 / std::max(1, target);
			const cfm::ExposureFit fit = cfm::exposure_fit(controls_.exposure_ms, target);
			if (fit == cfm::ExposureFit::TooLong) {
				// Belichtungszeit ist bekannt (manuell) und länger als ein Takt: das erklärt die Rate.
				title = text("HintExposureKnownTitle");
				body = text("HintExposureKnownText")
					       .arg(controls_.exposure_ms, 0, 'f', 1)
					       .arg(frame_ms, 0, 'f', 1)
					       .arg(std::lround(hint.a));
			} else if (fit == cfm::ExposureFit::Fits) {
				// Belichtung passt: der übliche Verdacht trifft nicht zu.
				title = text("HintExposureOkTitle");
				body = text("HintExposureOkText")
					       .arg(controls_.exposure_ms, 0, 'f', 1)
					       .arg(frame_ms, 0, 'f', 1);
			} else if (controls_.exposure == CtrlState::Auto) {
				title = text("HintExposureAutoTitle");
				body = text("HintExposureAutoText").arg(frame_ms, 0, 'f', 1);
			} else {
				title = text("HintExposureTitle");
				body = text("HintExposureText")
					       .arg(std::lround(hint.a))
					       .arg(hint.b, 0, 'f', 0)
					       .arg(frame_ms, 0, 'f', 1);
			}
			break;
		}
		case cfm::HintKind::RepeatedFrames:
			title = text("HintRepeatTitle").arg(std::lround(hint.a)).arg(std::lround(hint.b));
			body = text("HintRepeatText");
			break;
		case cfm::HintKind::Unsure:
			title = text("HintUnsureTitle");
			body = text("HintUnsureText");
			break;
		}
		hint_title_->setText(title);
		hint_text_->setText(body);
	}
};

} // namespace

void camera_fps_dock_register(void)
{
	auto *dock = new CameraFpsDock();
	if (!obs_frontend_add_dock_by_id(kDockId, obs_module_text("DockTitle"), dock)) {
		delete dock;
		blog(LOG_WARNING, "[camera-fps-meter] Dock konnte nicht angelegt werden");
	}
}

void camera_fps_dock_unregister(void)
{
	obs_frontend_remove_dock(kDockId);
}
