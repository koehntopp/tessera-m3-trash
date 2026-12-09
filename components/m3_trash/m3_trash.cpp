#include "m3_trash.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace esphome::m3_trash {

using tessera::Font;
namespace ui = tessera::ui;

// ---------------------------------------------------------------------------------------------------------------------
// The model: the bins the tile was given, when each goes out, and the colour its name says. No LVGL in this part.
// ---------------------------------------------------------------------------------------------------------------------

static constexpr int BINS = 6;
// The tile's options of kind entity, one a bin.
static const char *const KEY[BINS] = {"bin1", "bin2", "bin3", "bin4", "bin5", "bin6"};

// The colour of a kind of waste, by the words collection calendars use for it (the rules of the M3 waste card, in
// German, English, French and Dutch): paper blue, bio green, recycling and the yellow bag amber, glass purple, bulky
// waste slate, the rest the muted grey. The screen's own colours, so the bins keep them in both looks.
static theme::Role colour_of(const char *what) {
  std::string low = what;
  std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return std::tolower(c); });
  auto has = [&](std::initializer_list<const char *> words) {
    for (const char *word : words)
      if (low.find(word) != std::string::npos) return true;
    return false;
  };
  if (has({"papier", "paper", "karton", "carton", "cardboard"})) return theme::MARK_BLUE;
  if (has({"bio", "organi", "gruen", "grün", "gruengut", "compost", "gft", "tuinafval", "garden", "food"}))
    return theme::MARK_GREEN;
  if (has({"wertstoff", "gelb", "plastik", "plastic", "verpackung", "packag", "recycl", "lvp", "pmc", "pmd"}))
    return theme::MARK_AMBER;
  if (has({"glas", "glass", "verre"})) return theme::MARK_PURPLE;
  if (has({"sperr", "bulk", "encombrant", "grofvuil"})) return theme::SLATE;
  return theme::MUTED;
}

// The name the tile says: Home Assistant builds a sensor's friendly_name from the device's name and its own, and the
// device Waste Collection Schedule makes is named after the integration, so its sensors would read
// "Waste Collection Schedule Altpapier" on the tile; the tile shows the sensor's own part instead. A device renamed
// to anything else keeps its name as it is.
static std::string bin_name(const char *what) {
  static const char *prefix = "Waste Collection Schedule ";
  const size_t n = strlen(prefix);
  return strncmp(what, prefix, n) == 0 ? what + n : what;
}

// Days since 1970 of a civil date, so two dates subtract to whole days (Howard Hinnant's days_from_civil).
static int32_t civil_days(int year, unsigned month, unsigned day) {
  year -= month <= 2;
  const int32_t era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  return era * 146097 + static_cast<int32_t>(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
}

// The weekday of a day (days since 1970): 0 is Monday, since 1970-01-01 was a Thursday.
static unsigned weekday_of(int32_t day) {
  const int32_t w = (day + 3) % 7;
  return w < 0 ? static_cast<unsigned>(w + 7) : static_cast<unsigned>(w);
}

// Today on the screen's own calendar, as days since 1970; INT32_MIN while the clock is not set.
static int32_t today() {
  const uint32_t now = tessera::epoch();
  if (!now) return INT32_MIN;
  const tessera::LocalTime t = tessera::local_time(now);
  return civil_days(t.year, static_cast<unsigned>(t.month), static_cast<unsigned>(t.day));
}

// One bin: the sensor chosen for one of the tile's entity options, what its state says, and the colour of its name.
struct Bin {
  bool chosen = false, valid = false, dated = false;
  char entity[72] = "";
  char name[64] = "";
  theme::Role role = theme::MUTED;
  int32_t day = 0;   // the collection's day, days since 1970, when the state is a date
  int count = 0;     // the days to the collection, when the state is a number

  // The days to the collection; INT32_MIN while the clock is not set, the state is no date, or the count is past.
  // A count alone cannot become a day without today, so every shape waits for the clock the same way.
  int32_t days_from(int32_t now) const {
    if (!valid || now == INT32_MIN) return INT32_MIN;
    if (dated) return day - now;
    return count < 0 ? INT32_MIN : count;
  }
};

// The days a message state ("Bio in 6 days", "Plastikmüll in 10 tagen", the shape WCS's bin sensors use by
// default) still says; -1 when there is no number after the last " in ".
static int message_days(const char *state) {
  // The lead space lets "in 6 days" be read too, as if a type name stood in front of it.
  std::string low = " ";
  low += state;
  std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return std::tolower(c); });
  const char *in = nullptr;
  for (const char *p = low.c_str(); (p = strstr(p, " in ")) != nullptr; p += 1) in = p;
  if (!in) return -1;
  char *end = nullptr;
  const long n = strtol(in + 4, &end, 10);
  if (n < 0 || n > 3660 || end == in + 4) return -1;   // no days past ten years
  return (*end == 0 || std::isspace(static_cast<unsigned char>(*end))) ? static_cast<int>(n) : -1;
}

// The collection's day, days since 1970, INT32_MIN for none.
static int32_t bin_day(const Bin &b, int32_t now) {
  const int32_t days = b.days_from(now);
  return days == INT32_MIN ? INT32_MIN : now + days;
}

// The bins of a tile or the card: read once per on_state, drawn from on_tick.
struct Model {
  Bin bin[BINS];
  bool chosen = false;   // the person chose at least one bin
  bool any = false;      // at least one bin has a day to show

  void choose(const tessera::TileContext &c) {
    chosen = false;
    for (int i = 0; i < BINS; ++i) {
      Bin &b = bin[i];
      b = Bin{};
      snprintf(b.entity, sizeof(b.entity), "%s", c.options[KEY[i]] | "");
      b.chosen = b.entity[0] != 0;
      chosen = chosen || b.chosen;
    }
  }

  // The app sends each chosen bin under `entities` and its option's id, with its state and name, again at every change.
  void read(JsonObjectConst data) {
    JsonObjectConst entities = data["entities"];
    if (entities.isNull()) {
      // No bins in this message: a tile before the person chose any, or the card without its tile's word. Keep what
      // is known, so a card opened from a tile does not drop its bins on the next word without them.
      any = false;
      for (int i = 0; i < BINS; ++i) any = any || bin[i].valid;
      return;
    }
    any = false;
    for (int i = 0; i < BINS; ++i) {
      Bin &b = bin[i];
      b.valid = false;
      if (!b.chosen) continue;
      JsonObjectConst e = entities[KEY[i]];
      if (e.isNull()) continue;
      // The state is the days to the collection ("6"), the date itself ("2026-12-16", with or without a time), or the
      // message WCS's bin sensors send by default ("Bio in 6 days", "Plastikmüll in 10 tagen"), or "unavailable"
      // and "unknown" while the sensor has no value. A date is read first, since parsing it as a number would take
      // the year for a day count.
      const char *state = e["state"] | "";
      int y = 0, m = 0, d = 0;
      if (sscanf(state, "%4d-%2d-%2d", &y, &m, &d) == 3 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
        b.dated = true;
        b.day = civil_days(y, static_cast<unsigned>(m), static_cast<unsigned>(d));
        b.valid = true;
      } else {
        char *end = nullptr;
        const long n = strtol(state, &end, 10);
        int msg = -1;
        if (end != state && *end == 0 && n >= 0) {
          b.dated = false;
          b.count = static_cast<int>(n);
          b.valid = true;
        } else if ((msg = message_days(state)) >= 0) {
          b.dated = false;
          b.count = msg;
          b.valid = true;
        }
      }
      const std::string name = bin_name(e["name"] | "");
      snprintf(b.name, sizeof(b.name), "%s", name.c_str());
      b.role = colour_of(b.name);
      any = any || b.valid;
    }
  }

  // The bin that goes out next; -1 when none has a day to show.
  int next() const {
    const int32_t now = today();
    int best = -1;
    int32_t best_days = INT32_MAX;
    for (int i = 0; i < BINS; ++i) {
      const int32_t days = bin[i].days_from(now);
      if (days != INT32_MIN && days < best_days) best_days = days, best = i;
    }
    return best;
  }
};

// The bins of the tile the card was opened from (a card gets the tile's data, not its options).
static Model card_model;

// ---------------------------------------------------------------------------------------------------------------------
// Words
// ---------------------------------------------------------------------------------------------------------------------

// "Monday" .. "Sunday" in the screen's language.
static std::string weekday_text(const tessera::Plugin *plugin, int32_t day) {
  const std::string key = std::string("weekday_") + static_cast<char>('0' + weekday_of(day));
  return plugin->text(key.c_str());
}

// "Today", "Tomorrow", "In 3 days" — the screen's language. `day` is the collection's own day, so a language
// without a words-for-days form still reads as the weekday, not as today.
static std::string rel_text(const tessera::Plugin *plugin, int32_t days, int32_t day) {
  if (days == 0) return plugin->text("today");
  if (days == 1) return plugin->text("tomorrow");
  const std::string later = tessera::days_text(days);
  return later.empty() ? weekday_text(plugin, day) : later;
}

// "3 Dec" in the screen's language, from the words of the plugin.
static std::string short_date(const tessera::Plugin *plugin, int32_t day) {
  const tessera::LocalTime t = tessera::local_time(static_cast<uint32_t>(day) * 86400u + 43200u);
  char num[4];
  snprintf(num, sizeof(num), "%u", static_cast<unsigned>(t.day));
  const std::string key = std::string("month_") + static_cast<char>('0' + (static_cast<unsigned>(t.month) - 1) % 12);
  return tessera::fill(tessera::fill(plugin->text("date_format"), "d", num).c_str(), "m", plugin->text(key.c_str()));
}



// ---------------------------------------------------------------------------------------------------------------------
// Drawing helpers
// ---------------------------------------------------------------------------------------------------------------------

static int lh(Font f) { return ui::line_height(f); }

static void fill_role(lv_obj_t *o, theme::Role role) {
  if (o && !lv_color_eq(lv_obj_get_style_bg_color(o, LV_PART_MAIN), ui::color(role)))
    lv_obj_set_style_bg_color(o, ui::color(role), 0);
}

static void fill_color(lv_obj_t *o, lv_color_t c) {
  if (o && !lv_color_eq(lv_obj_get_style_bg_color(o, LV_PART_MAIN), c)) lv_obj_set_style_bg_color(o, c, 0);
}

static void ink(lv_obj_t *l, lv_color_t c) {
  if (l && !lv_color_eq(lv_obj_get_style_text_color(l, LV_PART_MAIN), c)) lv_obj_set_style_text_color(l, c, 0);
}

// A bin well in the way the M3 waste card draws one: the bin's colour washed over the card's ground, and the bin
// icon in that colour deepened with the look's ink, so light and dark both read.
static void well(lv_obj_t *disc, lv_obj_t *glyph, theme::Role role) {
  fill_color(disc, lv_color_mix(ui::color(role), ui::color(theme::CARD), 56));
  // On the light glass the well is pale, so the icon takes deep ink and reads on it; on the dark glass the well is
  // dark and the role's own colour reads on it.
  ink(glyph, lv_color_mix(ui::color(role), ui::color(theme::INK), theme::dark ? 192 : 128));
}

static void show(lv_obj_t *o, bool on) {
  if (!o) return;
  if (on == !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return;
  if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

// ---------------------------------------------------------------------------------------------------------------------
// The tile: the hero of the M3 waste card, and its timeline
// ---------------------------------------------------------------------------------------------------------------------

class CollectionTile : public tessera::Tile {
 public:
  explicit CollectionTile(M3Trash *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    tile_ = c.tile;
    model_.choose(c);
    snprintf(primary_, sizeof(primary_), "%s", c.options["hero_primary"] | "weekday");
    snprintf(icons_, sizeof(icons_), "%s", c.options["icons"] | "first");
    snprintf(title_, sizeof(title_), "%s", c.options["title"] | "");
    show_timeline_ = c.options["show_timeline"] | true;
    span_ = std::clamp(static_cast<int>(c.options["timeline_days"] | 14), 7, 28);
    // The wells of a day stand side by side, three of them at the most when the tile shows one per bin; the room
    // the row of them reaches is kept in the size of the hero.
    max_wells_ = strcmp(icons_, "multi") == 0 ? 3 : 1;

    // The parts, made once: on_state and on_tick only paint.
    const bool large = ui::large();
    disc_size_ = ui::px(large ? 46 : 34);
    dot_size_ = ui::px(large ? 12 : 9);
    title_l_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    main_l_ = ui::label(c.parent, Font::TITLE, theme::INK);
    sub_l_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    for (int i = 0; i < 3; ++i) {
      disc_[i] = ui::block(c.parent, theme::TRACK);
      lv_obj_set_style_radius(disc_[i], LV_RADIUS_CIRCLE, 0);
      glyph_[i] = ui::label(disc_[i], Font::ICON_SMALL, theme::INK);
      lv_obj_set_style_text_align(glyph_[i], LV_TEXT_ALIGN_CENTER, 0);
    }
    track_ = ui::block(c.parent, theme::TRACK);
    for (lv_obj_t *&dot : dots_) {
      dot = ui::block(c.parent, theme::MUTED);
      lv_obj_set_style_radius(dot, std::max(1, dot_size_ / 3), 0);
    }
    for (lv_obj_t *&a : axis_) a = ui::label(c.parent, Font::BODY, theme::SUBTLE);
    lay_out();
  }

  void on_state(JsonObjectConst data) override {
    model_.read(data);
    paint();
  }

  void on_tick(uint32_t) override { paint(); }

  void on_theme() override { paint(); }

  void on_tap() override {
    card_model = model_;
    tessera::open_card(plugin_->plugin_id(), "upcoming", "", tile_);
  }

 private:
  // Where the parts stand: the hero, and the timeline under it when there is room for it.
  void lay_out() {
    const int gap = ui::px(8);
    const int tl_h = dot_size_ + ui::px(6) + lh(Font::BODY);
    // First with room left for the timeline, then, when it does not fit, with the whole height.
    size_hero(width_, show_timeline_ ? height_ - gap - tl_h : height_);
    const bool stack = show_timeline_ && hero_h_ + gap + tl_h <= height_;
    tl_shown_ = stack;
    if (!tl_shown_) size_hero(width_, height_);   // no timeline: the hero may take its room back

    if (stack) {
      hero_y0_ = 0;
      place_hero(0, hero_y0_, width_);
      place_timeline(0, hero_h_ + gap, width_, height_ - hero_h_ - gap);
      return;
    }
    hero_y0_ = std::max(0, (height_ - hero_h_) / 2);
    place_hero(0, hero_y0_, width_);
    place_timeline(0, 0, 0, 0);   // no room: the parts of the timeline leave the glass
  }

  // How high the hero stands, how many of its three text rows it keeps, and how large its wells stay, in the room
  // it has. The wells shrink before the text rows go.
  void size_hero(int w, int h) {
    const int lb = lh(Font::BODY), lt = lh(Font::TITLE), li = lh(Font::ICON_SMALL);
    const int min_disc = li + ui::px(8);
    const int least[4] = {0, ui::px(44), ui::px(64), ui::px(90)};   // the text's least room beside the wells, a row
    const int wg = ui::px(4);   // the gap between two wells
    const int base_rows = title_[0] ? 3 : 2;   // the bins and when they come, the label when there is one
    for (int rows = base_rows; rows >= 1; --rows) {
      const int th = rows == 3 ? lb + lt + lb : rows == 2 ? lb + lt : lt;
      for (int d = disc_size_; d >= min_disc; d -= ui::px(6)) {
        if (w - max_wells_ * d - (max_wells_ - 1) * wg - ui::px(6) >= least[rows] && std::max(d, th) <= h) {
          beside_ = true, rows_ = rows, disc_used_ = d, hero_h_ = std::max(d, th);
          return;
        }
      }
    }
    beside_ = false;
    for (int rows = 3; rows >= 1; --rows) {
      const int th = rows == 3 ? lb + lt + lb : rows == 2 ? lb + lt : lt;
      for (int d = disc_size_; d >= min_disc; d -= ui::px(6)) {
        if (max_wells_ * d + (max_wells_ - 1) * wg <= w && d + ui::px(6) + th <= h) {
          rows_ = rows, disc_used_ = d, hero_h_ = d + ui::px(6) + th;
          return;
        }
      }
    }
    rows_ = 0, disc_used_ = 0, hero_h_ = lt;   // only the main line, whatever the room holds
  }

  // The hero: the bin wells, and the label, the main line and the bins of the day beside or under them.
  void place_hero(int x, int y, int w) {
    const int lb = lh(Font::BODY), lt = lh(Font::TITLE), li = lh(Font::ICON_SMALL);
    const int th = rows_ == 3 ? lb + lt + lb : rows_ == 2 ? lb + lt : lt;
    int tx = x, tw = w, ty = y;
    const int step = disc_used_ + ui::px(4);   // a well beside the next one, a gap between
    const int over = wells_ > 1 ? (wells_ - 1) * step : 0;   // the row of wells past its first
    if (beside_) {
      for (int i = 0; i < 3; ++i) {
        lv_obj_set_pos(disc_[i], x + i * step, y + std::max(0, (hero_h_ - disc_used_) / 2));
        lv_obj_set_size(disc_[i], disc_used_, disc_used_);
        lv_obj_set_size(glyph_[i], disc_used_, li);
        lv_obj_set_y(glyph_[i], (disc_used_ - li) / 2);
      }
      tx = x + over + disc_used_ + ui::px(6);
      tw = w - (tx - x);
      ty = y + std::max(0, (hero_h_ - th) / 2);
    } else {
      for (int i = 0; i < 3; ++i) {
        lv_obj_set_pos(disc_[i], x + i * step, y);
        lv_obj_set_size(disc_[i], disc_used_, disc_used_);
        lv_obj_set_size(glyph_[i], disc_used_, li);
        lv_obj_set_y(glyph_[i], (disc_used_ - li) / 2);
      }
      ty = disc_used_ ? y + disc_used_ + ui::px(6) : y;
    }
    hero_x_ = tx, hero_w_ = tw;
    const int tl = rows_ >= 3 ? lb : 0;   // the label's line, when the tile has one
    show(title_l_, rows_ >= 3);
    lv_obj_set_pos(title_l_, tx, ty);
    lv_obj_set_size(title_l_, tw, lb);
    lv_obj_set_pos(main_l_, tx, ty + tl);
    lv_obj_set_size(main_l_, tw, lt);
    show(sub_l_, rows_ >= 2);
    lv_obj_set_pos(sub_l_, tx, ty + tl + lt);
    lv_obj_set_size(sub_l_, tw, lb);
  }

  // The timeline: the track with a dot per bin, the bins of a day stacked, and today, the middle and the end below.
  void place_timeline(int x, int y, int w, int h) {
    const bool on = w > 0 && h > 0;
    show(track_, on);
    for (lv_obj_t *&dot : dots_) show(dot, on);
    for (lv_obj_t *&a : axis_) show(a, on);
    tl_x_ = x, tl_w_ = w;
    if (!on) return;
    const int lb = lh(Font::BODY), track_h = std::max(2, dot_size_ / 4);
    const int centre = y + (h - lb) / 2;
    dot_y_ = centre - dot_size_ / 2;
    lv_obj_set_pos(track_, x, centre - track_h / 2);
    lv_obj_set_size(track_, w, track_h);
    // The axis: today at the left, the middle and the end at their fractions of the span.
    lv_obj_set_pos(axis_[0], x, y + h - lb);
    lv_obj_set_size(axis_[0], w / 3, lb);
    lv_obj_set_pos(axis_[1], x + w / 3, y + h - lb);
    lv_obj_set_size(axis_[1], w - w / 3 - (w + 2) / 3, lb);
    lv_obj_set_style_text_align(axis_[1], LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(axis_[2], x + w - (w + 2) / 3, y + h - lb);
    lv_obj_set_size(axis_[2], (w + 2) / 3, lb);
    lv_obj_set_style_text_align(axis_[2], LV_TEXT_ALIGN_RIGHT, 0);
    ui::set_text(axis_[0], plugin_->text("today_short"));
    ui::set_text(axis_[1], tessera::format(plugin_->text("plus"), span_ / 2));
    ui::set_text(axis_[2], tessera::format(plugin_->text("plus"), span_));
  }

  // Every text and colour again, from the model and the clock. ui::set_text writes only what changed.
  void paint() {
    const int32_t now = today();
    const int best = model_.next();
    const int32_t days = best < 0 ? INT32_MIN : model_.bin[best].days_from(now);
    const bool any = days != INT32_MIN;

    // The wells in the colour of the day's bins: one, or one per bin that day.
    int wells = 0;
    if (any) {
      int count = 0;
      for (int i = 0; i < BINS; ++i)
        if (bin_day(model_.bin[i], now) == bin_day(model_.bin[best], now)) ++count;
      wells = strcmp(icons_, "multi") == 0 ? std::min(3, count) : 1;
    }
    if (wells != wells_) {
      // The words stand beside the wells, so where they stand depends on how many wells there are.
      wells_ = wells;
      place_hero(0, hero_y0_, width_);
    }
    for (int i = 0; i < 3; ++i) {
      show(disc_[i], i < wells && disc_used_ > 0);
      show(glyph_[i], i < wells && disc_used_ > 0);
      if (i < wells && disc_used_ > 0) {
        well(disc_[i], glyph_[i], role_of_day(i, now, best));
        ui::set_text(glyph_[i], ui::icon(0xF044C));   // recycle, a bin in the colour of its day
      }
    }
    if (!any) {
      // Nothing comes: the note takes the main line's place, in the muted ink.
      const std::string note = model_.chosen ? std::string(plugin_->text("none")) : std::string(plugin_->text("choose"));
      ui::set_font(main_l_, Font::TITLE);
      ui::set_text(main_l_, note);
      ui::set_color(main_l_, theme::MUTED);
      ui::set_text(sub_l_, "");
      for (lv_obj_t *&dot : dots_) show(dot, false);
      return;
    }

    // The words: the bins of the day lead, and the second line says when, as the tile's option says.
    std::string names;
    for (int i = 0; i < BINS; ++i)
      if (bin_day(model_.bin[i], now) == now + days) {
        if (!names.empty()) names += ", ";
        names += model_.bin[i].name;
      }
    std::string when;
    if (primary() == 2) when = short_date(plugin_, now + days);
    else if (primary() == 1 || days <= 1) when = rel_text(plugin_, days, now + days);
    else when = weekday_text(plugin_, now + days);
    ui::set_text(title_l_, title_);
    ui::set_color(title_l_, theme::MUTED);
    ui::set_text(sub_l_, when);
    ui::set_color(sub_l_, theme::MUTED);
    Font face = Font::TITLE;
    for (Font f : {Font::VALUE, Font::HEADLINE, Font::TITLE})
      if (ui::text_width(names, f) <= hero_w_ && lh(f) <= lh(Font::TITLE)) {
        face = f;
        break;
      }
    ui::set_font(main_l_, face);
    ui::set_text(main_l_, names);
    ui::set_color(main_l_, theme::INK);

    // The timeline: a dot per bin that comes within the span, the bins of a day stacked.
    if (!tl_shown_) return;
    int drawn = 0;
    for (int i = 0; i < BINS; ++i) {
      const Bin &b = model_.bin[i];
      const int32_t day = bin_day(b, now);
      const bool on = day != INT32_MIN && day - now <= span_ && drawn < BINS;
      show(dots_[i], on);
      if (!on) continue;
      // The bins of a day share their place, one a little beside the other, and the group stays inside the track.
      int same = 0, before = 0;
      for (int j = 0; j < BINS; ++j) {
        if (bin_day(model_.bin[j], now) != day) continue;
        if (j < i) ++before;
        ++same;
      }
      const int stack_w = dot_size_ + (same - 1) * ui::px(6);
      const int at = tl_x_ + static_cast<int>((tl_w_ - stack_w) * (static_cast<float>(day - now) / span_));
      lv_obj_set_pos(dots_[i], at + before * ui::px(6), dot_y_);
      lv_obj_set_size(dots_[i], dot_size_, dot_size_);
      fill_role(dots_[i], b.role);
      ++drawn;
    }
  }

  // The colour of the well of the `which`th bin of the day.
  theme::Role role_of_day(int which, int32_t now, int best) {
    int seen = 0;
    for (int i = 0; i < BINS; ++i) {
      if (bin_day(model_.bin[i], now) != bin_day(model_.bin[best], now)) continue;
      if (seen++ == which) return model_.bin[i].role;
    }
    return theme::MUTED;
  }

  int primary() const { return strcmp(primary_, "days") == 0 ? 1 : strcmp(primary_, "date") == 0 ? 2 : 0; }

  M3Trash *plugin_;
  Model model_;
  char primary_[8], icons_[8], title_[48];
  int width_ = 0, height_ = 0, tile_ = -1;
  int span_ = 14, disc_size_ = 0, dot_size_ = 0;
  int hero_h_ = 0, hero_x_ = 0, hero_w_ = 0, rows_ = 3, disc_used_ = 0;
  int wells_ = 1, max_wells_ = 1, hero_y0_ = 0;
  int tl_x_ = 0, tl_w_ = 0, dot_y_ = 0;
  bool show_timeline_ = true, tl_shown_ = false, beside_ = false;
  lv_obj_t *title_l_{}, *main_l_{}, *sub_l_{}, *track_{};
  lv_obj_t *disc_[3]{}, *glyph_[3]{}, *dots_[BINS]{}, *axis_[3]{};
};

// ---------------------------------------------------------------------------------------------------------------------
// The card: the bins of the tile it was opened from, soonest first
// ---------------------------------------------------------------------------------------------------------------------

class UpcomingCard : public tessera::Card {
 public:
  explicit UpcomingCard(M3Trash *plugin) : plugin_(plugin) {}

  void open(const tessera::CardContext &c) override {
    parent_ = c.parent;
    width_ = c.width;
    height_ = c.height;
    model_ = card_model;   // what the tile knows; on_state brings what changed since
    note_ = ui::label(parent_, Font::BODY_LARGE, theme::MUTED);
    lv_obj_set_width(note_, width_);
    paint();
  }

  void on_state(JsonObjectConst data) override {
    model_.read(data);
    paint();
  }

  void on_theme() override { paint(); }

 private:
  // The rows of the card, as many as fit: a dot in the bin's colour, its name, and the day at the right.
  void paint() {
    const int32_t now = today();
    int order[BINS], n = 0;
    for (int i = 0; i < BINS; ++i)
      if (model_.bin[i].days_from(now) != INT32_MIN) order[n++] = i;
    std::sort(order, order + n, [this, now](int a, int b) {
      const int32_t da = model_.bin[a].days_from(now), db = model_.bin[b].days_from(now);
      if (da != db) return da < db;
      return strcmp(model_.bin[a].name, model_.bin[b].name) < 0;
    });
    if (!n) {
      for (int i = 0; i < BINS; ++i) {
        show(rows_[i], false);
        show(dot_[i], false);
        show(when_[i], false);
      }
      show(note_, true);
      ui::set_text(note_, plugin_->text(model_.chosen ? "none" : "choose"));
      return;
    }
    show(note_, false);
    const int line = lh(Font::BODY_LARGE), gap = ui::px(10), dot = ui::px(12);
    const int step = line + gap;
    const int fit = std::max(1, std::min(n, (height_ + gap) / step));
    for (int i = 0; i < fit; ++i) {
      const Bin &b = model_.bin[order[i]];
      if (!rows_[i]) {
        rows_[i] = ui::label(parent_, Font::BODY_LARGE, theme::INK);
        dot_[i] = ui::block(parent_, theme::MUTED);
        lv_obj_set_style_radius(dot_[i], dot / 3, 0);
        when_[i] = ui::label(parent_, Font::BODY, theme::MUTED);
      }
      const int32_t days = b.days_from(now);
      const std::string when = days <= 1 ? rel_text(plugin_, days, now + days) : short_date(plugin_, now + days);
      const int when_w = ui::text_width(when, Font::BODY) + ui::px(2);
      lv_obj_set_pos(dot_[i], 0, i * step + (line - dot) / 2);
      lv_obj_set_size(dot_[i], dot, dot);
      fill_role(dot_[i], b.role);
      lv_obj_set_pos(when_[i], width_ - when_w, i * step + (line - lh(Font::BODY)) / 2);
      lv_obj_set_size(when_[i], when_w, lh(Font::BODY));
      ui::set_text(when_[i], when);
      lv_obj_set_pos(rows_[i], dot + ui::px(8), i * step + (line - lh(Font::BODY_LARGE)) / 2);
      lv_obj_set_size(rows_[i], std::max(1, width_ - dot - ui::px(8) - when_w - ui::px(8)), lh(Font::BODY_LARGE));
      ui::set_text(rows_[i], b.name);
      show(rows_[i], true);
    }
    for (int i = fit; i < BINS; ++i) show(rows_[i], false);
  }

  M3Trash *plugin_;
  Model model_;
  lv_obj_t *parent_{}, *note_{};
  int width_ = 0, height_ = 0;
  lv_obj_t *rows_[BINS]{}, *dot_[BINS]{}, *when_[BINS]{};
};

// ---------------------------------------------------------------------------------------------------------------------
// The plugin
// ---------------------------------------------------------------------------------------------------------------------

void M3Trash::setup() {
  add_tile("collection", [this]() { return new CollectionTile(this); });
  add_card("upcoming", [this]() { return new UpcomingCard(this); });
}

}  // namespace esphome::m3_trash
