#include "daikin280.h"
#include "protocol.h"
#include <cmath>

namespace esphome::daikin280 {
using namespace climate;
static ClimateFanMode fan_name(uint8_t code) {
  if (code == 10) return CLIMATE_FAN_AUTO;
  if (code == 11) return CLIMATE_FAN_QUIET;
  return code < 5 ? CLIMATE_FAN_LOW : code == 5 ? CLIMATE_FAN_MEDIUM : CLIMATE_FAN_HIGH;
}

void Daikin280Climate::transmit_state() {
  switch (this->mode) {
    case CLIMATE_MODE_COOL: this->last_mode_ = COOL; break;
    case CLIMATE_MODE_HEAT: this->last_mode_ = HEAT; break;
    case CLIMATE_MODE_FAN_ONLY: this->last_mode_ = FAN; break;
    case CLIMATE_MODE_DRY: this->last_mode_ = DRY; break;
    case CLIMATE_MODE_HEAT_COOL: this->last_mode_ = AUTO; break;
    case CLIMATE_MODE_OFF: break;  // Retain mode, clear only the power bit.
    default: return;
  }
  if (this->last_mode_ == DRY) this->fan_mode = CLIMATE_FAN_AUTO;
  const auto fan = fan_mode.value_or(CLIMATE_FAN_AUTO);
  if (fan_name(fan_code_) != fan)
    fan_code_ = fan == CLIMATE_FAN_AUTO ? 10 : fan == CLIMATE_FAN_QUIET ? 11 :
                fan == CLIMATE_FAN_LOW ? 3 : fan == CLIMATE_FAN_MEDIUM ? 5 : 6;
  const bool vertical = swing_mode == CLIMATE_SWING_VERTICAL || swing_mode == CLIMATE_SWING_BOTH;
  const bool horizontal = swing_mode == CLIMATE_SWING_HORIZONTAL || swing_mode == CLIMATE_SWING_BOTH;
  const float temp = std::isfinite(target_temperature) ? target_temperature : 24;
  const auto frame = encode(mode != CLIMATE_MODE_OFF, last_mode_, lroundf(clamp(temp, 16.f, 32.f)*2),
                            fan_code_, vertical, horizontal, preset == CLIMATE_PRESET_BOOST,
                            preset == CLIMATE_PRESET_ECO);
  auto tx = transmitter_->transmit();
  auto *data = tx.get_data();
  data->set_carrier_frequency(38000);
  data->reserve(584);
  send_frame(*data, frame);
  tx.perform();
}

bool Daikin280Climate::on_receive(remote_base::RemoteReceiveData data) {
  Frame f{};
  if (!receive_frame(data, f)) return false;
  last_mode_ = f[21] >> 4;
  switch (last_mode_) {
    case HEAT: mode = CLIMATE_MODE_HEAT; break;
    case COOL: mode = CLIMATE_MODE_COOL; break;
    case AUTO: mode = CLIMATE_MODE_HEAT_COOL; break;
    case DRY: mode = CLIMATE_MODE_DRY; break;
    case FAN: mode = CLIMATE_MODE_FAN_ONLY; break;
  }
  if (!(f[21] & 1)) mode = CLIMATE_MODE_OFF;
  if (last_mode_ != FAN && last_mode_ != DRY) target_temperature = f[22] / 2.f;
  fan_code_ = f[24] >> 4;
  fan_mode = fan_name(fan_code_);
  const bool v = f[24] & 15, h = f[25] & 15;
  swing_mode = v ? (h ? CLIMATE_SWING_BOTH : CLIMATE_SWING_VERTICAL)
                 : (h ? CLIMATE_SWING_HORIZONTAL : CLIMATE_SWING_OFF);
  preset = (f[29] & 1) ? CLIMATE_PRESET_BOOST :
           (f[32] & 4) ? CLIMATE_PRESET_ECO : CLIMATE_PRESET_NONE;
  publish_state();
  return true;
}
}  // namespace esphome::daikin280
