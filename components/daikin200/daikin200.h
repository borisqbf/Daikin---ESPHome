#pragma once
#include "esphome/components/climate_ir/climate_ir.h"

namespace esphome::daikin200 {
class Daikin200Climate : public climate_ir::ClimateIR {
 public:
  Daikin200Climate()
      : climate_ir::ClimateIR(16, 30, 1, true, true,
          {climate::CLIMATE_FAN_AUTO, climate::CLIMATE_FAN_QUIET, climate::CLIMATE_FAN_LOW,
           climate::CLIMATE_FAN_MEDIUM, climate::CLIMATE_FAN_MIDDLE, climate::CLIMATE_FAN_HIGH},
          {climate::CLIMATE_SWING_OFF, climate::CLIMATE_SWING_VERTICAL}) {}

 protected:
  void transmit_state() override;
  bool on_receive(remote_base::RemoteReceiveData data) override;
  uint8_t last_mode_{2};
  uint8_t vane_{0};
};
}  // namespace esphome::daikin200
