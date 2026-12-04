# DESIGN.md — Visual & UI Guidelines

## 1. Core Aesthetic (Anti-AI-Slop)
This UI follows a **calm, editorial, matte** aesthetic.
**Strictly forbidden:**
- Purple, indigo, or cyan gradients (especially on backgrounds, buttons, or text).
- Neon glows, colored box-shadows, or glowing borders.
- Heavy glassmorphism (`backdrop-blur`), decorative blur orbs, or mesh gradients.
- Sparkle icons (✨), magic wands, emojis as UI icons, or AI-generated illustrations.
- Pure `#000000` backgrounds or harsh `#FFFFFF` cards in light mode.

## 2. Color Tokens (Soft, Desaturated Pastels)
Use **only** these CSS variables. Do not invent new hex codes or arbitrary Tailwind color shades.

### Light Mode (Warm Paper)
- `--bg-canvas`: `#F7F5F0` (main page background)
- `--bg-surface`: `#FDFCF9` (cards, panels, modals)
- `--bg-subtle`: `#EFECE4` (hover states, inputs, secondary surfaces)
- `--border-subtle`: `#E2DDD3` (1px structural borders)
- `--text-primary`: `#2B2A27` (headings, main copy)
- `--text-muted`: `#6E6A63` (labels, captions, secondary text)
- `--accent-primary`: `#6B8E7B` (muted sage — primary buttons, active states)
- `--accent-secondary`: `#C98A75` (soft terracotta — highlights, badges)
- `--accent-info`: `#7895B2` (dusty blue — links, info tags)
- `--accent-danger`: `#C46D6D` (muted rose — destructive actions)

### Dark Mode (Soft Charcoal)
- `--bg-canvas`: `#1A1B1E` (main page background)
- `--bg-surface`: `#222428` (cards, panels, modals)
- `--bg-subtle`: `#2B2E34` (hover states, inputs, secondary surfaces)
- `--border-subtle`: `#343840` (1px structural borders)
- `--text-primary`: `#EAE7E1` (headings, main copy)
- `--text-muted`: `#9A9892` (labels, captions, secondary text)
- `--accent-primary`: `#8FB39E` (soft sage — desaturated so it doesn't vibrate on dark)
- `--accent-secondary`: `#D9A08B` (warm peach/terracotta)
- `--accent-info`: `#93AECB` (soft slate blue)
- `--accent-danger`: `#D68888` (soft coral red)

## 3. Surfaces, Depth & Layout
- **Flat & Matte:** Separate sections using background contrast (`canvas` vs. `surface`) and crisp `1px solid var(--border-subtle)` borders.
- **Shadows:** Avoid shadows on cards. Only use minimal, neutral shadows (`0 4px 12px rgba(0, 0, 0, 0.06)`) for floating elements like dropdowns or modals.
- **Radius:** Consistent, subtle rounding (`6px` for inputs/buttons, `10px` for cards). Never use overly bubbly `24px+` corners unless it's a pill badge.
- **Spacing:** Generous whitespace. Prefer clean lists and tables over nested card-in-card layouts.

## 4. Typography
- **UI Font:** Clean sans-serif (e.g., `Plus Jakarta Sans`, `DM Sans`, or system UI stack).
- **Mono Font:** `JetBrains Mono` or `IBM Plex Mono` for data, IDs, and code.
- **Hierarchy:** Use font weight (`500`/`600`) and `--text-muted` for hierarchy—never colorful text or oversized hero headings.

## 5. Icons
- **Library:** Use **Lucide** (or **Phosphor**) exclusively.
- **Style:** Monochrome, inheriting `currentColor`, consistent `stroke-width: 1.5` or `1.75`, standard sizes (`16px` inline, `20px` standalone).
- **No filled multicolor icons, no 3D icons, no emojis.**

## 6. Component Reuse Rule
Before creating any new UI component, inspect existing components in the project and reuse them. Do not invent one-off button styles, custom badges, or inconsistent spacing.
