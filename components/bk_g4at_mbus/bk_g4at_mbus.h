#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/preferences.h"

#include "esphome/components/uart/uart.h"
#include "esphome/components/time/real_time_clock.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"

namespace esphome {
namespace bk_g4at_mbus {

class BKG4ATMbus : public Component {
 public:
  BKG4ATMbus(uart::UARTComponent *uart, time::RealTimeClock *rtc) : uart_(uart), rtc_(rtc) {}

  void set_sensors(sensor::Sensor *vol, sensor::Sensor *daily, sensor::Sensor *yearly) {
    vol_ = vol;
    daily_ = daily;
    yearly_ = yearly;
  }

  void set_update_text_sensor(text_sensor::TextSensor *ts) { last_update_ = ts; }

  void set_year_start_2026(float v) { year_start_2026_ = v; }
  void set_poll_interval_ms(uint32_t v) { poll_interval_ms_ = v; }
  void set_response_timeout_ms(uint32_t v) { response_timeout_ms_ = v; }

  void setup() override;
  void loop() override;

 private:
  enum State { IDLE, WAITING } state_{IDLE};

  uart::UARTComponent *uart_{nullptr};
  time::RealTimeClock *rtc_{nullptr};

  sensor::Sensor *vol_{nullptr};
  sensor::Sensor *daily_{nullptr};
  sensor::Sensor *yearly_{nullptr};
  text_sensor::TextSensor *last_update_{nullptr};

  uint32_t poll_interval_ms_{60000};
  uint32_t response_timeout_ms_{500};
  float year_start_2026_{0.0f};

  uint32_t last_poll_ms_{0};
  uint32_t rx_start_ms_{0};

  uint8_t rx_buf_[256];
  size_t rx_len_{0};

  // Persistente Werte (NVS)
  ESPPreferenceObject pref_day_start_;
  ESPPreferenceObject pref_year_start_;
  ESPPreferenceObject pref_last_day_;
  ESPPreferenceObject pref_last_year_;

  float day_start_{0.0f};
  float year_start_{0.0f};
  int last_day_{0};
  int last_year_{2026};

  bool prefs_loaded_{false};

  void load_prefs_();
  void save_day_prefs_();
  void save_year_prefs_();

  void send_poll_();
  void process_frame_();

  float parse_volume_bcd_(const uint8_t *data, size_t len);
  void update_timestamp_();

  void maybe_init_year_start_();
  void update_day_year_rollover_(float volume);
};

}  // namespace bk_g4at_mbus
}  // namespace esphome
