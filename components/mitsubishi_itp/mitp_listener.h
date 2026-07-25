#pragma once

#include <map>

#include "itp_packetprocessor.h"

namespace esphome {
namespace mitsubishi_itp {

static constexpr char LISTENER_TAG[] = "mitsubishi_itp.listener";

class MITPListener : public itp_packet::PacketProcessor {
 public:
  virtual void publish() = 0;  // Publish only if the underlying state has changed

  virtual void setup(){};  // Called during hub-component setup();
  virtual void using_internal_temperature(const bool using_internal){};

  // Called with the merged {code -> value} table after both Functions1 and
  // Functions2 responses have been received. Individual response packets
  // reach process_packet() as usual, but only the parent hub knows when
  // both halves have arrived and can hand over a complete table.
  virtual void function_codes_updated(const std::map<uint8_t, uint8_t> &codes){};
};

}  // namespace mitsubishi_itp
}  // namespace esphome
