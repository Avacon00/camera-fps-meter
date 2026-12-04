// Dock "Camera FPS Meter": zeigt geliefert und neu der gewählten Kamera, dazu die letzten 30 Sekunden.
// Farben und Maße nach DESIGN.md (ruhig, matt, keine Verläufe, keine Leuchteffekte).
// SPDX-License-Identifier: GPL-2.0-or-later
#include "dock.h"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

#include <string>

#include <algorithm>
#include <cmath>
#include <deque>
#include <vector>

#include <QApplication>
#include <QComboBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "meter_registry.hpp"

namespace {

constexpr const char *kDockId = "camera-fps-meter-dock";
constexpr int kTickMs = 250;
constexpr size_t kHistoryPoints = 120; // 30 Sekunden bei 4 Werten pro Sekunde

struct Tokens {
	QColor canvas, surface, subtle, border, text, muted, accent;
};

Tokens tokens_for(const QWidget *w)
{
	const bool dark = w->palette().color(QPalette::Window).lightness() < 128;
	if (dark)
		return {"#1A1B1E", "#222428", "#2B2E34", "#343840", "#EAE7E1", "#9A9892", "#8FB39E"};
	return {"#F7F5F0", "#FDFCF9", "#EFECE4", "#E2DDD3", "#2B2A27", "#6E6A63", "#6B8E7B"};
}

QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

// Verlauf der gelieferten Bilder pro Sekunde über die letzten 30 Sekunden.
class SparkWidget : public QWidget {
public:
	explicit SparkWidget(QWidget *parent = nullptr) : QWidget(parent)
	{
		setMinimumHeight(100);
		setMaximumHeight(150);
		setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	}

	void set_history(const std::deque<double> &h)
	{
		history_ = h;
		update();
	}

protected:
	void paintEvent(QPaintEvent *) override
	{
		const Tokens t = tokens_for(this);
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing, true);

		QFont small = QFontDatabase::systemFont(QFontDatabase::FixedFont);
		small.setPixelSize(10);
		p.setFont(small);

		const int left = 26, right = 6, top = 6, bottom = 16;
		const QRectF area(left, top, width() - left - right, height() - top - bottom);
		double ymax = 60.0;
		for (double v : history_)
			ymax = std::max(ymax, v);
		ymax = std::ceil(ymax / 10.0) * 10.0;

		for (double v = 0; v <= ymax + 0.1; v += 20.0) { // Linien und Zahlen bei 0, 20, 40, 60 ...
			const double y = area.bottom() - area.height() * v / ymax;
			p.setPen(QPen(t.border, 1));
			p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
			p.setPen(t.muted);
			p.drawText(QRectF(0, y - 7, left - 4, 14), Qt::AlignRight | Qt::AlignVCenter, QString::number(int(v)));
		}
		p.setPen(t.muted);
		p.drawText(QRectF(area.left(), area.bottom() + 2, 60, 12), Qt::AlignLeft | Qt::AlignVCenter, "-30 s");
		p.drawText(QRectF(area.right() - 60, area.bottom() + 2, 60, 12), Qt::AlignRight | Qt::AlignVCenter, "0");

		if (history_.size() < 2)
			return;
		const double step = area.width() / double(kHistoryPoints - 1);
		const double x0 = area.right() - step * double(history_.size() - 1);
		QPainterPath path;
		for (size_t i = 0; i < history_.size(); i++) {
			const QPointF pt(x0 + step * double(i), area.bottom() - area.height() * history_[i] / ymax);
			if (i == 0)
				path.moveTo(pt);
			else
				path.lineTo(pt);
		}
		QPen pen(t.accent, 2);
		pen.setJoinStyle(Qt::RoundJoin);
		pen.setCapStyle(Qt::RoundCap);
		p.setPen(pen);
		p.setBrush(Qt::NoBrush);
		p.drawPath(path);

		const QPointF last = path.currentPosition();
		p.setPen(QPen(t.surface, 2));
		p.setBrush(t.accent);
		p.drawEllipse(last, 4, 4);
	}

private:
	std::deque<double> history_;
};

class CameraFpsDock : public QWidget {
public:
	CameraFpsDock() : QWidget(nullptr)
	{
		setObjectName("cfmRoot");
		auto *root = new QVBoxLayout(this);
		root->setContentsMargins(12, 12, 12, 12);
		root->setSpacing(10);

		combo_ = new QComboBox(this);
		root->addWidget(combo_);

		auto *numbers = new QHBoxLayout();
		numbers->setSpacing(16);
		numbers->addLayout(make_column(text("Delivered"), delivered_value_, delivered_unit_, 44));
		numbers->addLayout(make_column(text("New"), new_value_, new_unit_, 44));
		root->addLayout(numbers);

		status_ = new QLabel(this);
		status_->setWordWrap(true);
		root->addWidget(status_);

		detail_ = new QLabel(this);
		detail_->setWordWrap(true);
		root->addWidget(detail_);

		history_title_ = new QLabel(text("Last30"), this);
		root->addWidget(history_title_);
		spark_ = new SparkWidget(this);
		root->addWidget(spark_);

		record_button_ = new QPushButton(text("RecordStart"), this);
		record_button_->setEnabled(false);
		QObject::connect(record_button_, &QPushButton::clicked, this, [this]() { toggle_recording(); });
		root->addWidget(record_button_);
		record_info_ = new QLabel(this);
		record_info_->setWordWrap(true);
		record_info_->setTextInteractionFlags(Qt::TextSelectableByMouse);
		root->addWidget(record_info_);
		root->addStretch(1); // überschüssige Höhe bleibt leer, das Dock wird nicht in die Länge gezogen

		setMinimumWidth(200);
		apply_style();
		show_empty();

		auto *timer = new QTimer(this);
		QObject::connect(timer, &QTimer::timeout, this, [this]() { tick(); });
		timer->start(kTickMs);
	}

private:
	QComboBox *combo_ = nullptr;
	QLabel *delivered_value_ = nullptr, *delivered_unit_ = nullptr;
	QLabel *new_value_ = nullptr, *new_unit_ = nullptr;
	QLabel *status_ = nullptr, *detail_ = nullptr, *history_title_ = nullptr, *record_info_ = nullptr;
	QPushButton *record_button_ = nullptr;
	SharedMeterPtr current_;
	SparkWidget *spark_ = nullptr;
	std::vector<QLabel *> muted_labels_;

	std::vector<SharedMeterPtr> meters_;
	std::string list_signature_;
	const SharedMeter *selected_ = nullptr;
	std::deque<double> history_;
	bool record_error_ = false;

	QBoxLayout *make_column(const QString &title, QLabel *&value, QLabel *&unit, int px)
	{
		auto *col = new QVBoxLayout();
		col->setSpacing(0);
		auto *t = new QLabel(title, this);
		t->setProperty("muted", true);
		value = new QLabel("–", this);
		value->setObjectName("cfmBig"); // Größe kommt aus dem Stylesheet, damit das OBS-Theme sie nicht überstimmt
		(void)px;
		unit = new QLabel("FPS", this);
		unit->setProperty("muted", true);
		col->addWidget(t);
		col->addWidget(value);
		col->addWidget(unit);
		muted_labels_.push_back(t);
		muted_labels_.push_back(unit);
		return col;
	}

	void apply_style()
	{
		const Tokens t = tokens_for(this);
		setStyleSheet(QString("#cfmRoot { background: %1; }"
				      "QLabel { color: %2; background: transparent; }"
				      "QLabel[muted=\"true\"] { color: %3; }"
				      "QLabel#cfmBig { font-family: 'JetBrains Mono', 'IBM Plex Mono', monospace; font-size: 40px; font-weight: 600; }"
				      "QComboBox { background: %4; color: %2; border: 1px solid %5; border-radius: 6px; padding: 4px 8px; }"
				      "QPushButton { background: %4; color: %2; border: 1px solid %5; border-radius: 6px; padding: 6px 10px; }"
				      "QPushButton:disabled { color: %3; }"
				      "QComboBox QAbstractItemView { background: %1; color: %2; border: 1px solid %5; }")
				      .arg(t.surface.name(), t.text.name(), t.muted.name(), t.subtle.name(), t.border.name()));
		for (QLabel *l : {status_, detail_, history_title_, record_info_})
			l->setProperty("muted", l != status_);
		for (QLabel *l : {status_, detail_, history_title_, record_info_}) {
			l->style()->unpolish(l);
			l->style()->polish(l);
		}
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
		current_.reset();
		record_button_->setEnabled(false);
		record_button_->setText(text("RecordStart"));
		record_info_->setText("");
		delivered_value_->setText("–");
		new_value_->setText("–");
		status_->setText(text("NoFilter"));
		detail_->setText("");
		history_.clear();
		spark_->set_history(history_);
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
			history_.clear();
		}

		current_ = m;
		cfm::Snapshot s;
		bool recording = false;
		std::string rec_path;
		{
			std::lock_guard<std::mutex> g(m->lock);
			s = m->meter.snapshot(static_cast<int64_t>(os_gettime_ns()));
			recording = m->recording();
			rec_path = m->rec.frames_path;
		}
		record_button_->setEnabled(true);
		record_button_->setText(text(recording ? "RecordStop" : "RecordStart"));
		if (recording)
			record_info_->setText(text("RecordingTo").arg(QString::fromStdString(rec_path)));
		else if (record_error_)
			record_info_->setText(text("RecordFailed"));
		else
			record_info_->setText("");
		show(s);
	}

	void show(const cfm::Snapshot &s)
	{
		const bool no_data = s.signal_lost || (s.warming_up && s.delivered_fps <= 0.0);
		delivered_value_->setText(no_data ? "–" : QString::number(static_cast<int>(s.delivered_fps + 0.5)));

		QString neu = "–";
		if (!no_data) {
			if (s.status == cfm::NewStatus::Unsure || s.status == cfm::NewStatus::Quiet)
				neu = QString("%1–%2").arg(static_cast<int>(s.new_fps_low + 0.5)).arg(static_cast<int>(s.new_fps_high + 0.5));
			else
				neu = QString::number(static_cast<int>(s.new_fps + 0.5));
		}
		new_value_->setText(neu);

		QString status, detail;
		if (s.signal_lost) {
			status = text("StatusNoSignal");
		} else if (s.warming_up) {
			status = text("StatusCollecting");
		} else {
			switch (s.status) {
			case cfm::NewStatus::Learning:
				status = text("StatusLearning");
				break;
			case cfm::NewStatus::NoRepeats:
				status = text("StatusNoRepeats");
				break;
			case cfm::NewStatus::Separated:
				status = text("StatusSeparated");
				break;
			case cfm::NewStatus::Unsure:
				status = text("StatusUnsure");
				break;
			case cfm::NewStatus::Quiet:
				status = text("StatusQuiet");
				break;
			}
			detail = text("LongestGap").arg(static_cast<int>(s.max_gap_ms + 0.5));
		}
		status_->setText(status);
		detail_->setText(detail);

		// Aufwärmphase: noch kein Wert, also nichts zeichnen. Kein Signal zählt als 0.
		if (s.signal_lost)
			history_.push_back(0.0);
		else if (!no_data)
			history_.push_back(s.delivered_fps);
		while (history_.size() > kHistoryPoints)
			history_.pop_front();
		spark_->set_history(history_);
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
