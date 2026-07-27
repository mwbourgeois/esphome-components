#pragma once

#include "esphome/components/text_sensor/text_sensor.h"
#include "../mitp_listener.h"
#include "esphome/core/log.h"

using namespace itp_packet;

namespace esphome {
namespace mitsubishi_itp {

class MITPTextSensor : public MITPListener, public text_sensor::TextSensor {
 public:
  void publish() override {
    // Only publish if force, or a change has occurred and we have a real value
    if (mitp_text_sensor_state_.has_value() && mitp_text_sensor_state_.value() != state) {
      publish_state(mitp_text_sensor_state_.value());
    }
  }

 protected:
  optional<std::string> mitp_text_sensor_state_;
};

class ActualFanSensor : public MITPTextSensor {
  void process_packet(const RunStateGetResponsePacket &packet) override {
    mitp_text_sensor_state_ = ACTUAL_FAN_SPEED_NAMES[packet.get_actual_fan_speed()];
  }
};

class ErrorCodeSensor : public MITPTextSensor {
  void process_packet(const ErrorStateGetResponsePacket &packet) override;
};

class ThermostatBatterySensor : public MITPTextSensor {
  void process_packet(const ThermostatSensorStatusPacket &packet) override;
};

// Formats the full function-code table as a single space-separated string,
// e.g. "01:1 02:2 03:1 07:3 25:1 27:1". Reflects the last-read state from
// the heat pump's EEPROM. Empty until both Functions1 and Functions2 have
// been received (see MitsubishiUART::function_codes_available()).
// Only compiled when function codes are enabled; final validation prevents
// this sensor being declared without the flag.
#ifdef USE_MITP_FUNCTION_CODES
class FunctionCodesSensor : public MITPTextSensor {
 public:
  void function_codes_updated(const std::map<uint8_t, uint8_t> &codes) override;
};
#endif

}  // namespace mitsubishi_itp
}  // namespace esphome
