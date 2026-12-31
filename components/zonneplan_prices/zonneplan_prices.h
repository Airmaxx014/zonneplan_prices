#pragma once

#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace zonneplan_prices {

class ZonneplanPrices :
    public esphome::Component,
    public tessera::Plugin {
 public:
  void setup() override;

  float get_setup_priority() const override {
    return esphome::setup_priority::DATA;
  }
};

class ZonneplanTile : public tessera::Tile {
 public:
  explicit ZonneplanTile(const tessera::Plugin *plugin);

  void create(const tessera::TileContext &context) override;
  void on_state(JsonObjectConst data) override;
  void on_tick(uint32_t epoch) override;
  void on_theme() override;

 private:
  static constexpr int MAX_BARS = 48;

  const tessera::Plugin *plugin_;

  lv_obj_t *title_{nullptr};
  lv_obj_t *current_{nullptr};
  lv_obj_t *stats_{nullptr};
  lv_obj_t *average_{nullptr};
  lv_obj_t *chart_{nullptr};
  lv_obj_t *now_marker_{nullptr};

  lv_obj_t *bars_[MAX_BARS]{};

  float prices_[MAX_BARS]{};
  int64_t start_time_{0};

  int count_{0};
  int period_{48};

  bool show_current_{true};
  bool show_stats_{true};
  bool show_average_{true};

  float minimum_{0};
  float maximum_{0};
  float average_price_{0};
  float current_price_{0};

  int chart_x_{0};
  int chart_y_{0};
  int chart_width_{0};
  int chart_height_{0};

  void update_chart();
  void update_labels();
  void update_now_marker(uint32_t epoch);
  uint32_t price_color(float price) const;
};

}  // namespace zonneplan_prices
