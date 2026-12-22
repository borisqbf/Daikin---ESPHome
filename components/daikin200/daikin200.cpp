#include "daikin200.h"
#include "protocol.h"
#include <cmath>

namespace esphome::daikin200 {
using namespace climate;
static constexpr ClimateFanMode FANS[] = {
    CLIMATE_FAN_AUTO, CLIMATE_FAN_QUIET, CLIMATE_FAN_LOW,
    CLIMATE_FAN_MEDIUM, CLIMATE_FAN_MIDDLE, CLIMATE_FAN_HIGH};

void Daikin200Climate::transmit_state() {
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
  uint8_t fan = 0;
  for (uint8_t i = 0; i < 6; ++i)
    if (this->fan_mode.value_or(CLIMATE_FAN_AUTO) == FANS[i]) fan = i;
  const auto vane = this->swing_mode == CLIMATE_SWING_VERTICAL ? 15 : this->vane_;
  const auto temp = std::isfinite(this->target_temperature) ? this->target_temperature : 24.0f;
  const auto frame = encode(this->mode != CLIMATE_MODE_OFF, this->last_mode_,
                            lroundf(clamp(temp, 16.0f, 30.0f)), fan, vane);
  auto tx = this->transmitter_->transmit();
  auto *data = tx.get_data();
  data->set_carrier_frequency(38000);
  data->reserve(408);
  send_frame(*data, frame);
  tx.perform();
}

bool Daikin200Climate::on_receive(remote_base::RemoteReceiveData data) {
  Frame f{};
  if (!receive_frame(data, f)) return false;
  this->last_mode_ = f[14] >> 4;
  if (!(f[14] & 1)) this->mode = CLIMATE_MODE_OFF;
  else {
    switch (this->last_mode_) {
      case HEAT: this->mode = CLIMATE_MODE_HEAT; break;
      case COOL: this->mode = CLIMATE_MODE_COOL; break;
      case AUTO: this->mode = CLIMATE_MODE_HEAT_COOL; break;
      case DRY: this->mode = CLIMATE_MODE_DRY; break;
      case FAN: this->mode = CLIMATE_MODE_FAN_ONLY; break;
    }
  }
  if (this->last_mode_ != FAN && this->last_mode_ != DRY)
    this->target_temperature = 9 + f[17] / 2.0f;
  this->fan_mode = FANS[f[18] >> 4];
  const auto vane = f[18] & 15;
  if (vane <= 4) this->vane_ = vane;
  this->swing_mode = vane <= 4 ? CLIMATE_SWING_OFF : CLIMATE_SWING_VERTICAL;
  this->publish_state();
  return true;
}
}  // namespace esphome::daikin200
