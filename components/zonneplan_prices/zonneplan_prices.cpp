#include "zonneplan_prices.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "esphome/core/log.h"

namespace zonneplan_prices {

static const char *const TAG = "zonneplan_prices";

ZonneplanTile::ZonneplanTile(const tessera::Plugin *plugin)
    : plugin_(plugin) {}

void ZonneplanPrices::setup() {
  add_tile("prices", [this]() {
    return new ZonneplanTile(this);
  });
}

void ZonneplanTile::create(
    const tessera::TileContext &c) {

  period_ = c.options["period"] | 48;
  show_current_ = c.options["show_current"] | true;
  show_stats_ = c.options["show_stats"] | true;
  show_average_ = c.options["show_average"] | true;

  title_ = tessera::ui::label(
      c.parent, tessera::Font::TITLE, tessera::theme::INK);

  current_ = tessera::ui::label(
      c.parent, tessera::Font::VALUE, tessera::theme::INK);

  stats_ = tessera::ui::label(
      c.parent, tessera::Font::BODY, tessera::theme::MUTED);

  average_ = tessera::ui::label(
      c.parent, tessera::Font::BODY, tessera::theme::MUTED);

  tessera::ui::set_text(title_, "Zonneplan");

  lv_obj_set_pos(title_, 0, 0);
  lv_obj_set_width(title_, c.width);

  lv_obj_set_pos(current_, 0, 35);
  lv_obj_set_width(current_, c.width);

  lv_obj_set_pos(stats_, 0, 75);
  lv_obj_set_width(stats_, c.width);

  lv_obj_set_pos(average_, 0, 100);
  lv_obj_set_width(average_, c.width);

  chart_x_ = 0;
  chart_y_ = 135;
  chart_width_ = c.width;
  chart_height_ = std::max(40, c.height - chart_y_ - 8);

  chart_ = lv_obj_create(c.parent);
  lv_obj_remove_style_all(chart_);
  lv_obj_set_pos(chart_, chart_x_, chart_y_);
  lv_obj_set_size(chart_, chart_width_, chart_height_);
  lv_obj_clear_flag(chart_, LV_OBJ_FLAG_SCROLLABLE);

  now_marker_ = lv_obj_create(c.parent);
  lv_obj_remove_style_all(now_marker_);
  lv_obj_set_style_bg_color(
      now_marker_, lv_color_hex(0x2196F3), 0);
  lv_obj_set_style_bg_opa(
      now_marker_, LV_OPA_COVER, 0);
  lv_obj_set_size(now_marker_, 2, chart_height_);
  lv_obj_add_flag(now_marker_, LV_OBJ_FLAG_HIDDEN);

  for (int i = 0; i < MAX_BARS; i++) {
    bars_[i] = lv_obj_create(chart_);
    lv_obj_remove_style_all(bars_[i]);
    lv_obj_set_style_radius(bars_[i], 2, 0);
    lv_obj_set_style_bg_opa(
        bars_[i], LV_OPA_COVER, 0);
    lv_obj_add_flag(bars_[i], LV_OBJ_FLAG_HIDDEN);
  }
}

uint32_t ZonneplanTile::price_color(float price) const {
  if (price < 0.0f) return 0x800080;
  if (price < 0.20f) return 0x2196F3;
  if (price < 0.25f) return 0x8BC34A;
  if (price < 0.30f) return 0x4CAF50;
  if (price < 0.35f) return 0xCDDC39;
  if (price < 0.40f) return 0xFFEB3B;
  if (price < 0.45f) return 0xFF9800;
  return 0xF44336;
}

void ZonneplanTile::on_state(JsonObjectConst data) {
  count_ = 0;
  minimum_ = INFINITY;
  maximum_ = -INFINITY;
  average_price_ = 0;
  current_price_ = NAN;

  const JsonArrayConst times =
      data["attributes"]["forecast_times"].as<JsonArrayConst>();

  const JsonArrayConst values =
      data["attributes"]["forecast_prices"].as<JsonArrayConst>();

  if (times.isNull() || values.isNull()) {
    update_labels();
    return;
  }

  if (times.size() == 0 || values.size() == 0) {
    update_labels();
    return;
  }

  start_time_ = times[0].as<int64_t>();

  float sums[MAX_BARS] = {};
  int samples[MAX_BARS] = {};

  const size_t total = std::min(times.size(), values.size());

  for (size_t i = 0; i < total; i++) {
    const int64_t timestamp = times[i].as<int64_t>();

    // Original ApexCharts price conversion.
    const float price =
        values[i].as<float>() / 10000000.0f;

    if (!std::isfinite(price)) continue;

    const int bucket =
        static_cast<int>((timestamp - start_time_) / 3600);

    if (bucket < 0 || bucket >= MAX_BARS) continue;

    sums[bucket] += price;
    samples[bucket]++;

    minimum_ = std::min(minimum_, price);
    maximum_ = std::max(maximum_, price);

    if (timestamp <= static_cast<int64_t>(tessera::epoch())) {
      current_price_ = price;
    }
  }

  count_ = std::min(period_, MAX_BARS);

  float total_price = 0;
  int total_samples = 0;

  for (int i = 0; i < count_; i++) {
    if (samples[i] > 0) {
      prices_[i] = sums[i] / samples[i];
      total_price += sums[i];
      total_samples += samples[i];
    } else {
      prices_[i] = NAN;
    }
  }

  if (total_samples > 0) {
    average_price_ = total_price / total_samples;
  }

  update_chart();
  update_labels();
  update_now_marker(tessera::epoch());
}

void ZonneplanTile::update_chart() {
  if (count_ <= 0) return;

  float low = 0;
  float high = 0;

  for (int i = 0; i < count_; i++) {
    if (!std::isfinite(prices_[i])) continue;
    low = std::min(low, prices_[i]);
    high = std::max(high, prices_[i]);
  }

  if (high <= low) high = low + 0.01f;

  const int gap = 2;
  const int bar_width =
      std::max(2, (chart_width_ - gap * count_) / count_);

  for (int i = 0; i < MAX_BARS; i++) {
    if (i >= count_ || !std::isfinite(prices_[i])) {
      lv_obj_add_flag(bars_[i], LV_OBJ_FLAG_HIDDEN);
      continue;
    }

    lv_obj_clear_flag(bars_[i], LV_OBJ_FLAG_HIDDEN);

    const float normalized =
        (prices_[i] - low) / (high - low);

    const int height = std::max(
        3, static_cast<int>(normalized * chart_height_));

    const int x = i * (chart_width_ / count_);
    const int y = chart_height_ - height;

    lv_obj_set_pos(bars_[i], x, y);
    lv_obj_set_size(bars_[i], bar_width, height);

    lv_obj_set_style_bg_color(
        bars_[i],
        lv_color_hex(price_color(prices_[i])),
        0);
  }
}

void ZonneplanTile::update_labels() {
  if (count_ == 0) {
    tessera::ui::set_text(
        current_, "Geen forecast");
    tessera::ui::set_text(stats_, "");
    tessera::ui::set_text(average_, "");
    return;
  }

  char buffer[96];

  if (show_current_ && std::isfinite(current_price_)) {
    snprintf(buffer, sizeof(buffer),
             "Nu: EUR %.3f/kWh", current_price_);
    tessera::ui::set_text(current_, buffer);
  } else {
    tessera::ui::set_text(current_, "");
  }

  if (show_stats_) {
    snprintf(buffer, sizeof(buffer),
             "Min: %.3f   Max: %.3f",
             minimum_, maximum_);
    tessera::ui::set_text(stats_, buffer);
  } else {
    tessera::ui::set_text(stats_, "");
  }

  if (show_average_) {
    snprintf(buffer, sizeof(buffer),
             "Gemiddeld: %.3f EUR/kWh",
             average_price_);
    tessera::ui::set_text(average_, buffer);
  } else {
    tessera::ui::set_text(average_, "");
  }
}

void ZonneplanTile::update_now_marker(uint32_t epoch) {
  if (!start_time_ || count_ == 0) return;

  const float hours =
      (static_cast<int64_t>(epoch) - start_time_) / 3600.0f;

  if (hours < 0 || hours >= count_) {
    lv_obj_add_flag(now_marker_, LV_OBJ_FLAG_HIDDEN);
    return;
  }

  lv_obj_clear_flag(now_marker_, LV_OBJ_FLAG_HIDDEN);

  const int x =
      chart_x_ + static_cast<int>(
          hours * chart_width_ / count_);

  lv_obj_set_pos(now_marker_, x, chart_y_);
}

void ZonneplanTile::on_tick(uint32_t epoch) {
  update_now_marker(epoch);
}

void ZonneplanTile::on_theme() {
  // Bars use explicit price colours.
  // Labels use Tessera theme roles.
}

}  // namespace zonneplan_prices
