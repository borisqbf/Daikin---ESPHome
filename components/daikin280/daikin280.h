#pragma once
#include "esphome/components/climate_ir/climate_ir.h"

namespace esphome::daikin280 {
class Daikin280Climate : public climate_ir::ClimateIR {
 public:
  Daikin280Climate()
      : climate_ir::ClimateIR(16, 32, 0.5, true, true,
          {climate::CLIMATE_FAN_AUTO, climate::CLIMATE_FAN_QUIET, climate::CLIMATE_FAN_LOW,
           climate::CLIMATE_FAN_MEDIUM, climate::CLIMATE_FAN_HIGH},
          {climate::CLIMATE_SWING_OFF, climate::CLIMATE_SWING_VERTICAL, climate::CLIMATE_SWING_HORIZONTAL, climate::CLIMATE_SWING_BOTH},
          {climate::CLIMATE_PRESET_NONE, climate::CLIMATE_PRESET_BOOST, climate::CLIMATE_PRESET_ECO}) {}

 protected:
  void transmit_state() override;
  bool on_receive(remote_base::RemoteReceiveData data) override;
  uint8_t last_mode_{3};
  uint8_t fan_code_{10};
};
}  // namespace esphome::daikin280
