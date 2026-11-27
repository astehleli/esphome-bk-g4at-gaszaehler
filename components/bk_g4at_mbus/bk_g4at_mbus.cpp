#include "bk_g4at_mbus.h"

namespace esphome {
namespace bk_g4at_mbus {

static const char *const TAG = "bk_g4at_mbus";

void BKG4ATMbus::setup() {
  last_poll_ms_ = millis() - poll_interval_ms_;
  load_prefs_();
}

void BKG4ATMbus::load_prefs_() {
  if (prefs_loaded_) return;

  // Namespace "bk_g4at" ist frei waehlbar, sollte aber stabil bleiben
  pref_day_start_ = global_preferences->make_preference<float>(fnv1_hash("bk_g4at_day_start"));
  pref_year_start_ = global_preferences->make_preference<float>(fnv1_hash("bk_g4at_year_start"));
  pref_last_day_ = global_preferences->make_preference<int>(fnv1_hash("bk_g4at_last_day"));
  pref_last_year_ = global_preferences->make_preference<int>(fnv1_hash("bk_g4at_last_year"));

  // Defaults, falls nix gespeichert ist
  day_start_ = 0.0f;
  year_start_ = 0.0f;
  last_day_ = 0;
  last_year_ = 2026;

  pref_day_start_.load(&day_start_);
  pref_year_start_.load(&year_start_);
  pref_last_day_.load(&last_day_);
  pref_last_year_.load(&last_year_);

  prefs_loaded_ = true;

  ESP_LOGI(TAG, "Prefs geladen: day_start=%.3f year_start=%.3f last_day=%d last_year=%d",
           day_start_, year_start_, last_day_, last_year_);
}

void BKG4ATMbus::save_day_prefs_() {
  pref_day_start_.save(&day_start_);
  pref_last_day_.save(&last_day_);
}

void BKG4ATMbus::save_year_prefs_() {
  pref_year_start_.save(&year_start_);
  pref_last_year_.save(&last_year_);
}

void BKG4ATMbus::loop() {
  const uint32_t now = millis();

  // Poll ausloesen
  if (state_ == IDLE && (now - last_poll_ms_ >= poll_interval_ms_)) {
    send_poll_();
    rx_len_ = 0;
    state_ = WAITING;
    last_poll_ms_ = now;
    rx_start_ms_ = now;
    return;
  }

  // Antwort sammeln
  if (state_ == WAITING) {
    while (uart_ != nullptr && uart_->available() && rx_len_ < sizeof(rx_buf_)) {
      uint8_t b;
      if (!uart_->read_byte(&b)) break;

      // Auf Startbyte 0x68 synchronisieren, Reste vom vorigen Telegramm verwerfen
      if (rx_len_ == 0 && b != 0x68) continue;

      rx_buf_[rx_len_++] = b;

      // Long Frame: 68 L L 68 <L Bytes> CS 16  ->  Gesamtlaenge = L + 6
      if (rx_len_ >= 4 && rx_buf_[3] == 0x68 && rx_buf_[1] == rx_buf_[2] &&
          rx_len_ >= (size_t) rx_buf_[1] + 6) {
        process_frame_();
        state_ = IDLE;
        return;
      }
    }

    // Timeout
    if (now - rx_start_ms_ >= response_timeout_ms_) {
      if (rx_len_ > 0) process_frame_();
      else ESP_LOGW(TAG, "Keine Antwort vom Zaehler (0 Bytes)");
      state_ = IDLE;
      return;
    }
  }
}

void BKG4ATMbus::send_poll_() {
  const uint8_t poll[5] = {0x10, 0x5B, 0x00, 0x5B, 0x16};
  if (uart_ == nullptr) return;
  uint8_t dummy;
  while (uart_->available()) uart_->read_byte(&dummy);
  uart_->write_array(poll, sizeof(poll));
  uart_->flush();
  ESP_LOGD(TAG, "Poll gesendet");
}

float BKG4ATMbus::parse_volume_bcd_(const uint8_t *data, size_t len) {
  for (size_t i = 0; i + 5 < len; i++) {
    if (data[i] == 0x0C && data[i + 1] == 0x13) {
      uint32_t value = 0;
      uint32_t factor = 1;
      for (int b = 0; b < 4; b++) {
        uint8_t byte = data[i + 2 + b];
        uint8_t lsn = byte & 0x0F;
        uint8_t msn = (byte >> 4) & 0x0F;
        value += lsn * factor; factor *= 10;
        value += msn * factor; factor *= 10;
      }
      return ((float) value) / 1000.0f;
    }
  }
  return -1.0f;
}

void BKG4ATMbus::update_timestamp_() {
  if (last_update_ == nullptr || rtc_ == nullptr) return;
  auto t = rtc_->now();
  if (!t.is_valid()) {
    last_update_->publish_state("Zeit nicht synchron");
    return;
  }
  char buf[32];
  snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
           t.year, t.month, t.day_of_month, t.hour, t.minute, t.second);
  last_update_->publish_state(buf);
}

void BKG4ATMbus::maybe_init_year_start_() {
  // Nur wenn year_start noch nicht sinnvoll gesetzt ist
  if (year_start_ == 0.0f && year_start_2026_ > 0.0f) {
    year_start_ = year_start_2026_;
    last_year_ = 2026;
    save_year_prefs_();
    ESP_LOGI(TAG, "year_start initialisiert mit year_start_2026=%.3f", year_start_2026_);
  }
}

void BKG4ATMbus::update_day_year_rollover_(float volume) {
  if (rtc_ == nullptr) return;
  auto t = rtc_->now();
  if (!t.is_valid()) return;

  if (t.day_of_month != last_day_) {
    day_start_ = volume;
    last_day_ = t.day_of_month;
    save_day_prefs_();
  }

  if (t.month == 1 && t.day_of_month == 1 && t.year != last_year_) {
    year_start_ = volume;
    last_year_ = t.year;
    save_year_prefs_();
  }
}

void BKG4ATMbus::process_frame_() {
  ESP_LOGD(TAG, "Antwort empfangen: len=%u", (unsigned) rx_len_);

  // Stelle sicher, dass prefs geladen sind
  load_prefs_();
  
  // Debug: kompletten RX Buffer als HEX ausgeben
  char line[3 * 256 + 1];
  size_t pos = 0;
  for (size_t i = 0; i < rx_len_ && i < 256; i++) {
    int n = snprintf(&line[pos], sizeof(line) - pos, "%02X ", rx_buf_[i]);
    if (n <= 0) break;
    pos += (size_t) n;
    if (pos >= sizeof(line) - 1) break;
  }
  if (pos > 0 && line[pos - 1] == ' ') line[pos - 1] = '\0';
  ESP_LOGD(TAG, "RX HEX: %s", line);

  // Rahmen und Pruefsumme kontrollieren: 68 L L 68 <L Bytes> CS 16
  if (rx_len_ < 6 || rx_buf_[0] != 0x68 || rx_buf_[3] != 0x68 || rx_buf_[1] != rx_buf_[2]) {
    ESP_LOGW(TAG, "Kein gueltiger Long Frame (len=%u)", (unsigned) rx_len_);
    return;
  }
  const size_t l = rx_buf_[1];
  if (rx_len_ != l + 6 || rx_buf_[l + 5] != 0x16) {
    ESP_LOGW(TAG, "Frame unvollstaendig oder Stoppbyte fehlt (len=%u, erwartet=%u)",
             (unsigned) rx_len_, (unsigned) (l + 6));
    return;
  }
  uint8_t cs = 0;
  for (size_t i = 4; i < 4 + l; i++) cs += rx_buf_[i];
  if (cs != rx_buf_[4 + l]) {
    ESP_LOGW(TAG, "Pruefsumme falsch: berechnet=%02X, empfangen=%02X", cs, rx_buf_[4 + l]);
    return;
  }

  float volume = parse_volume_bcd_(rx_buf_, rx_len_);
  if (volume < 0) {
    ESP_LOGW(TAG, "Volumenfeld (0C 13 ....) nicht gefunden");
    return;
  }

  maybe_init_year_start_();
  update_day_year_rollover_(volume);

  const float daily = volume - day_start_;
  const float yearly = volume - year_start_;

  if (vol_ != nullptr) vol_->publish_state(volume);
  if (daily_ != nullptr) daily_->publish_state(daily);
  if (yearly_ != nullptr) yearly_->publish_state(yearly);

  update_timestamp_();
}

}  // namespace bk_g4at_mbus
}  // namespace esphome
