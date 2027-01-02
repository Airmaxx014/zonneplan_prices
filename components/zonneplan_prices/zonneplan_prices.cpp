#include "zonneplan_prices.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace esphome::zonneplan_prices {

static constexpr const char *TAG = "zonneplan_prices";

void ZonneplanPrices::setup() {
  add_tile("prices", [this]() -> tessera::Tile * {
    return new ZonneplanTile(this);
  });
}

ZonneplanTile::ZonneplanTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

void ZonneplanTile::create(const tessera::TileContext &c) {
  const char *period = c.options["period"] | "48";
  period_ = std::atoi(period);
  if (period_ != 24 && period_ != 48) period_ = 48;
  show_current_ = c.options["show_current"] | true;
  show_stats_ = c.options["show_stats"] | true;
  show_average_ = c.options["show_average"] | true;

  title_ = tessera::ui::label(c.parent, tessera::Font::TITLE, theme::INK);
  current_ = tessera::ui::label(c.parent, tessera::Font::VALUE, theme::INK);
  stats_ = tessera::ui::label(c.parent, tessera::Font::BODY, theme::MUTED);
  average_ = tessera::ui::label(c.parent, tessera::Font::BODY, theme::MUTED);
  selected_ = tessera::ui::label(c.parent, tessera::Font::BODY, theme::INK);
  tessera::ui::set_text(selected_, "Tik op een balk voor de prijs");
  lv_obj_set_pos(selected_, 0, 125);
  lv_obj_set_width(selected_, c.width);

  tessera::ui::set_text(title_, plugin_->text("title"));
  lv_obj_set_pos(title_, 0, 0);
  lv_obj_set_width(title_, c.width);
  lv_obj_set_pos(current_, 0, 35);
  lv_obj_set_width(current_, c.width);
  lv_obj_set_pos(stats_, 0, 75);
  lv_obj_set_width(stats_, c.width);
  lv_obj_set_pos(average_, 0, 100);
  lv_obj_set_width(average_, c.width);

  const int chart_y = 155;
  normal_chart_y_ = chart_y;
  normal_chart_height_ = std::max(40, c.height - chart_y - 8);
  chart_width_ = c.width;
  chart_height_ = normal_chart_height_;
  chart_ = lv_obj_create(c.parent);
  lv_obj_remove_style_all(chart_);
  lv_obj_set_pos(chart_, 0, chart_y);
  lv_obj_set_size(chart_, chart_width_, chart_height_);
  lv_obj_clear_flag(chart_, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(chart_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(chart_, on_chart_event, LV_EVENT_CLICKED, this);

  now_marker_ = lv_obj_create(chart_);
  lv_obj_remove_style_all(now_marker_);
  lv_obj_set_style_bg_color(now_marker_, lv_color_hex(0x2196F3), 0);
  lv_obj_set_style_bg_opa(now_marker_, LV_OPA_COVER, 0);
  lv_obj_set_size(now_marker_, 2, chart_height_);
  lv_obj_add_flag(now_marker_, LV_OBJ_FLAG_HIDDEN);

  for (int i = 0; i < MAX_BARS; ++i) {
    bars_[i] = lv_obj_create(chart_);
    lv_obj_remove_style_all(bars_[i]);
    lv_obj_set_style_radius(bars_[i], 2, 0);
    lv_obj_set_style_bg_opa(bars_[i], LV_OPA_COVER, 0);
    lv_obj_add_flag(bars_[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(bars_[i], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(bars_[i], on_bar_event, LV_EVENT_CLICKED, this);
  }
}

void ZonneplanTile::on_bar_event(lv_event_t *event) {
  auto *tile = static_cast<ZonneplanTile *>(lv_event_get_user_data(event));
  lv_event_stop_bubbling(event);
  if (tile == nullptr) return;
  lv_obj_t *target = lv_event_get_target(event);
  for (int i = 0; i < MAX_BARS; ++i) {
    if (tile->bars_[i] == target) {
      tile->select_bar(i);
      break;
    }
  }
}

void ZonneplanTile::on_chart_event(lv_event_t *event) {
  auto *tile = static_cast<ZonneplanTile *>(lv_event_get_user_data(event));
  if (tile != nullptr) tile->toggle_chart_size();
}

void ZonneplanTile::select_bar(int index) {
  if (index < 0 || index >= count_ || !std::isfinite(prices_[index])) return;
  selected_index_ = index;
  const int64_t timestamp = start_time_ + static_cast<int64_t>(index) * 3600;
  const time_t value = static_cast<time_t>(timestamp);
  struct tm local_time{};
  char time_buffer[32] = "";
  if (localtime_r(&value, &local_time) != nullptr) {
    std::snprintf(time_buffer, sizeof(time_buffer), "%02d:00-%02d:00", local_time.tm_hour, (local_time.tm_hour + 1) % 24);
  }
  char message[96];
  std::snprintf(message, sizeof(message), "%s  EUR %.4f/kWh", time_buffer, prices_[index]);
  tessera::ui::set_text(selected_, message);
}

void ZonneplanTile::toggle_chart_size() {
  chart_expanded_ = !chart_expanded_;
  if (chart_expanded_) {
    lv_obj_add_flag(title_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(current_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(stats_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(average_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(selected_, 4, 4);
    chart_width_ = lv_obj_get_width(lv_obj_get_parent(chart_));
    chart_height_ = lv_obj_get_height(lv_obj_get_parent(chart_)) - 34;
    lv_obj_set_pos(chart_, 0, 34);
  } else {
    lv_obj_clear_flag(title_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(current_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(stats_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(average_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(selected_, 0, 125);
    chart_width_ = lv_obj_get_width(lv_obj_get_parent(chart_));
    chart_height_ = normal_chart_height_;
    lv_obj_set_pos(chart_, 0, normal_chart_y_);
  }
  lv_obj_set_size(chart_, chart_width_, chart_height_);
  lv_obj_set_size(now_marker_, 2, chart_height_);
  update_chart();
  update_now_marker(static_cast<uint32_t>(tessera::epoch()));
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
  average_price_ = 0.0f;
  current_price_ = NAN;

  // Entity fields are normally placed in attributes. Accept the other
  // payload locations used by older/newer Tessera bridges as well.
  JsonVariantConst times_value = data["attributes"]["forecast_times"].isNull()
      ? data["forecast_times"] : data["attributes"]["forecast_times"];
  JsonVariantConst prices_value = data["attributes"]["forecast_prices"].isNull()
      ? data["forecast_prices"] : data["attributes"]["forecast_prices"];
  if (times_value.isNull()) times_value = data["fields"]["forecast_times"];
  if (prices_value.isNull()) prices_value = data["fields"]["forecast_prices"];
  if (times_value.isNull()) times_value = data["x"]["attributes"]["forecast_times"];
  if (prices_value.isNull()) prices_value = data["x"]["attributes"]["forecast_prices"];
  if (times_value.isNull()) times_value = data["x"]["forecast_times"];
  if (prices_value.isNull()) prices_value = data["x"]["forecast_prices"];

  const JsonArrayConst times = times_value.as<JsonArrayConst>();
  const JsonArrayConst values = prices_value.as<JsonArrayConst>();
  // Tessera's "epoch" field kind maps a wildcard path to its first value,
  // while "numbers" preserves the whole list. Zonneplan's forecast is
  // evenly spaced at 30-minute intervals, so expand the first epoch here.
  const bool have_time_list = !times.isNull() && times.size() > 0;
  const int64_t first_time = have_time_list ? times[0].as<int64_t>() : times_value.as<int64_t>();
  if (values.isNull() || values.size() == 0 || first_time <= 0) {
    const char *wait = data["wait"] | data["x"]["wait"] | "";
    if (wait[0] != '\0') {
      char message[64];
      std::snprintf(message, sizeof(message), "Tessera: %s", wait);
      tessera::ui::set_text(current_, message);
      tessera::ui::set_text(stats_, "");
      tessera::ui::set_text(average_, "");
    } else {
      update_labels();
    }
    return;
  }

  const size_t total = have_time_list ? std::min(times.size(), values.size()) : values.size();
  start_time_ = first_time;

  float sums[MAX_BARS] = {};
  int samples[MAX_BARS] = {};
  const int64_t now = tessera::epoch();

  for (size_t i = 0; i < total; ++i) {
    const int64_t timestamp = have_time_list ? times[i].as<int64_t>() : first_time + static_cast<int64_t>(i) * 1800;
    const float price = values[i].as<float>() / 10000000.0f;
    if (timestamp <= 0 || !std::isfinite(price)) continue;

    const int bucket = static_cast<int>((timestamp - start_time_) / 3600);
    if (bucket < 0 || bucket >= MAX_BARS) continue;

    sums[bucket] += price;
    ++samples[bucket];
    minimum_ = std::min(minimum_, price);
    maximum_ = std::max(maximum_, price);
    if (timestamp <= now) current_price_ = price;
  }

  count_ = std::min(period_, MAX_BARS);
  float sum = 0.0f;
  int sample_count = 0;
  for (int i = 0; i < count_; ++i) {
    if (samples[i] > 0) {
      prices_[i] = sums[i] / samples[i];
      sum += sums[i];
      sample_count += samples[i];
    } else {
      prices_[i] = NAN;
    }
  }
  if (sample_count > 0) {
    average_price_ = sum / sample_count;
  } else {
    count_ = 0;
    minimum_ = maximum_ = 0.0f;
  }

  update_chart();
  update_labels();
  update_now_marker(static_cast<uint32_t>(now));
}

void ZonneplanTile::update_chart() {
  if (count_ <= 0 || chart_width_ <= 0 || chart_height_ <= 0) return;

  float low = INFINITY;
  float high = -INFINITY;
  for (int i = 0; i < count_; ++i) {
    if (!std::isfinite(prices_[i])) continue;
    low = std::min(low, prices_[i]);
    high = std::max(high, prices_[i]);
  }
  if (!std::isfinite(low) || !std::isfinite(high)) {
    for (auto *bar : bars_) lv_obj_add_flag(bar, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  if (high <= low) high = low + 0.01f;

  const int gap = 2;
  const int slot = chart_width_ / count_;
  const int bar_width = std::max(2, slot - gap);
  for (int i = 0; i < MAX_BARS; ++i) {
    if (i >= count_ || !std::isfinite(prices_[i])) {
      lv_obj_add_flag(bars_[i], LV_OBJ_FLAG_HIDDEN);
      continue;
    }
    lv_obj_clear_flag(bars_[i], LV_OBJ_FLAG_HIDDEN);
    const float normalized = (prices_[i] - low) / (high - low);
    const int height = std::max(3, static_cast<int>(normalized * chart_height_));
    const int x = i * slot;
    lv_obj_set_pos(bars_[i], x, chart_height_ - height);
    lv_obj_set_size(bars_[i], bar_width, height);
    lv_obj_set_style_bg_color(bars_[i], lv_color_hex(price_color(prices_[i])), 0);
  }
}

void ZonneplanTile::update_labels() {
  if (count_ == 0) {
    tessera::ui::set_text(current_, plugin_->text("no_data"));
    tessera::ui::set_text(stats_, "");
    tessera::ui::set_text(average_, "");
    return;
  }

  char buffer[96];
  if (show_current_ && std::isfinite(current_price_)) {
    std::snprintf(buffer, sizeof(buffer), "%s: EUR %.3f/kWh", plugin_->text("now"), current_price_);
    tessera::ui::set_text(current_, buffer);
  } else {
    tessera::ui::set_text(current_, "");
  }

  if (show_stats_ && std::isfinite(minimum_) && std::isfinite(maximum_)) {
    std::snprintf(buffer, sizeof(buffer), "%s: %.3f   %s: %.3f", plugin_->text("minimum"), minimum_, plugin_->text("maximum"), maximum_);
    tessera::ui::set_text(stats_, buffer);
  } else {
    tessera::ui::set_text(stats_, "");
  }

  if (show_average_) {
    std::snprintf(buffer, sizeof(buffer), "%s: %.3f EUR/kWh", plugin_->text("average"), average_price_);
    tessera::ui::set_text(average_, buffer);
  } else {
    tessera::ui::set_text(average_, "");
  }
}

void ZonneplanTile::update_now_marker(uint32_t epoch) {
  if (!start_time_ || count_ == 0) return;
  const float hours = (static_cast<int64_t>(epoch) - start_time_) / 3600.0f;
  if (hours < 0.0f || hours >= count_) {
    lv_obj_add_flag(now_marker_, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_obj_clear_flag(now_marker_, LV_OBJ_FLAG_HIDDEN);
  const int x = static_cast<int>(hours * chart_width_ / count_);
  lv_obj_set_pos(now_marker_, x, 0);
}

void ZonneplanTile::on_tick(uint32_t epoch) {
  update_now_marker(epoch);
}

void ZonneplanTile::on_theme() {
  if (title_) tessera::ui::set_color(title_, theme::INK);
  if (current_) tessera::ui::set_color(current_, theme::INK);
  if (stats_) tessera::ui::set_color(stats_, theme::MUTED);
  if (average_) tessera::ui::set_color(average_, theme::MUTED);
  if (selected_) tessera::ui::set_color(selected_, theme::INK);
  if (now_marker_) {
    lv_obj_set_style_bg_color(now_marker_, lv_color_hex(0x2196F3), 0);
  }
  update_chart();
  update_labels();
  update_now_marker(static_cast<uint32_t>(tessera::epoch()));
}

}  // namespace esphome::zonneplan_prices
