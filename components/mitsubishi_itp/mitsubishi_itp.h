#pragma once

#include <map>

#include "esphome/core/application.h"
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#ifdef USE_TIME
#include "esphome/components/time/real_time_clock.h"
#endif
#include "esphome/components/climate/climate.h"
#ifdef USE_API
#include "esphome/components/api/custom_api_device.h"
#endif
#include "mitp_listener.h"
#include "itp_packets.h"
#include "itp_packetprocessor.h"
#include "mitp_bridge.h"
#include "mitp_mhk.h"
#include <map>

using namespace itp_packet;

namespace esphome {
namespace mitsubishi_itp {

static constexpr char TAG[] = "mitsubishi_itp";

const uint8_t MITP_MIN_TEMP = 16;  // Degrees C
const uint8_t MITP_MAX_TEMP = 31;  // Degrees C
const float MITP_TEMPERATURE_STEP = 0.5;

inline const char *TEMPERATURE_SOURCE_INTERNAL = "Internal";
inline const char *TEMPERATURE_SOURCE_THERMOSTAT = "Thermostat";

const auto MAX_RECALL_MODE_INDEX = climate::ClimateMode::CLIMATE_MODE_DRY;

class MitsubishiUART : public PollingComponent,
                       public climate::Climate,
                       public PacketProcessor
#ifdef USE_API
    ,
                       public api::CustomAPIDevice
#endif
{
 public:
  /**
   * Create a new MitsubishiUART with the specified esphome::uart::UARTComponent.
   */
  MitsubishiUART(uart::UARTComponent *hp_uart_comp);

  // Used to restore state of previous MITP-specific settings (like temperature source or pass-thru mode)
  // Most other climate-state is preserved by the heatpump itself and will be retrieved after connection
  void setup() override;

  // Called repeatedly (used for UART receiving/forwarding)
  void loop() override;

  // Called periodically as PollingComponent (used for UART sending periodically)
  void update() override;

  // Returns default traits for MITP
  climate::ClimateTraits traits() override { return climate_traits_; }

  // Returns a reference to traits for MITP to be used during configuration
  // TODO: Maybe replace this with specific functions for the traits needed in configuration (a la the override
  // fuctions)
  climate::ClimateTraits &config_traits() { return climate_traits_; }

  // Dumps some configuration data that we may have missed in the real-time logs
  void dump_config() override;

  // Called to instruct a change of the climate controls
  void control(const climate::ClimateCall &call) override;

  // Set thermostat UART component
  void set_thermostat_uart(uart::UARTComponent *uart);

  // Listener-sensors
  void register_listener(MITPListener *listener) { this->listeners_.push_back(listener); }

  // Temperature Source config
  void set_temperature_source_timeout_ms(const uint32_t timeout) { this->temperature_source_timeout_ms_ = timeout; }
  void set_temperature_source_echo_ms(const uint32_t echo_interval) {
    this->temperature_source_echo_ms_ = echo_interval;
  }

  // Returns true if select was valid (even if not yet successful) to indicate select component
  // should optimistically publish
  bool select_temperature_source(const std::string &state);
  bool select_vane_position(const std::string &state);
  bool select_horizontal_vane_position(const std::string &state);

  // Used by external sources to report a temperature
  void temperature_source_report(const std::string &temperature_source, const float &v);

  // Button triggers
  void reset_filter_status();

#ifdef USE_MITP_FUNCTION_CODES
  // Function codes (installer-menu settings, e.g. function 27 = fan-thermo-off
  // in cool mode). Opt-in via `function_codes: true` on the climate platform —
  // most equipment (all wall units observed) reports an empty table, so this
  // whole path compiles out by default. Retrieved from the heat pump once per
  // connect via Functions1/Functions2 GET packets. Persisted in the heat
  // pump's EEPROM; this cache reflects the last read, not a live copy.
  //
  // Returns an empty map until both Functions1 and Functions2 responses have
  // arrived. Individual values are 1/2/3; see equipment service manual for
  // per-code meanings.
  const std::map<uint8_t, uint8_t> &get_function_codes() const { return function_codes_; }
  bool function_codes_available() const { return functions_1_received_ && functions_2_received_; }
  // Discards the cache and re-requests both halves. Cache goes to
  // function_codes_available() == false until both responses land.
  void refresh_function_codes();

  // Writes a single function code to the heat pump's EEPROM. Read-modify-write:
  // requires function_codes_available() to be true so the two raw halves are
  // in cache; mutates the byte for `code` in whichever half owns it, then
  // sends both FUNCTIONS_SET packets in sequence. Both must land for the
  // heat pump to commit.
  //
  // value must be 1..3 per protocol. Returns false if the cache is not yet
  // populated, the code is not present on the device, or the value is out of
  // range; the write is not attempted in any of those cases.
  //
  // On success, the local cache (function_codes_ + raw halves) is updated
  // optimistically before send. A subsequent refresh_function_codes()
  // reconciles against the actual EEPROM state.
  bool set_function_code(uint8_t code, uint8_t value);

#ifdef USE_API
 protected:
  // Trampoline for the ESPHome API service. ESPHome's user-service framework
  // only instantiates its arg-marshalling templates for a small set of
  // primitives (bool, int32_t, float, string, and vectors of those), so the
  // signature must be int32_t. Callbacks must be void-returning, so this
  // adapter narrows and dispatches. Failures are already logged inside
  // set_function_code with WARN/ERROR severity.
  void on_set_function_code_service_(int32_t code, int32_t value) {
    if (code < 0 || code > 255 || value < 0 || value > 255) {
      ESP_LOGW(TAG, "set_function_code service called with out-of-range args (code=%d value=%d).",
               static_cast<int>(code), static_cast<int>(value));
      return;
    }
    this->set_function_code(static_cast<uint8_t>(code), static_cast<uint8_t>(value));
  }

 public:
#endif  // USE_API
#endif  // USE_MITP_FUNCTION_CODES

  // Zone control
  bool set_zone_active(uint8_t zone, bool active);
  void set_zones_enabled(bool enabled) { zones_enabled_ = enabled; }

  // Turns on or off Kumo emulation mode
  void set_enhanced_mhk_support(const bool supports) { enhanced_mhk_support_ = supports; }

  // Turns on or off MHK Fahrenheit conversion correction
  void set_mhk_f_correction(const bool enabled) { mhk_f_correction_ = enabled; }

  // Enables the recall setpoint feature
  void set_recall_setpoint(const bool enabled) { recall_setpoint_ = enabled; }

#ifdef USE_TIME
  void set_time_source(time::RealTimeClock *rtc) { time_source_ = rtc; }
#endif

 protected:
  void route_packet_(const Packet &packet);
  float get_corrected_temp_for_packet_(const Packet &packet, const float temp);

  void process_packet(const Packet &packet) override;
  void process_packet(const ConnectRequestPacket &packet) override;
  void process_packet(const ConnectResponsePacket &packet) override;
  void process_packet(const CapabilitiesRequestPacket &packet) override;
  void process_packet(const CapabilitiesResponsePacket &packet) override;
  void process_packet(const GetRequestPacket &packet) override;
  void process_packet(const SettingsGetResponsePacket &packet) override;
  void process_packet(const CurrentTempGetResponsePacket &packet) override;
  void process_packet(const StatusGetResponsePacket &packet) override;
  void process_packet(const RunStateGetResponsePacket &packet) override;
  void process_packet(const ErrorStateGetResponsePacket &packet) override;
#ifdef USE_MITP_FUNCTION_CODES
  void process_packet(const Functions1GetResponsePacket &packet) override;
  void process_packet(const Functions2GetResponsePacket &packet) override;
#endif
  void process_packet(const SettingsSetRequestPacket &packet) override;
  void process_packet(const RemoteTemperatureSetRequestPacket &packet) override;
  void process_packet(const ThermostatSensorStatusPacket &packet) override;
  void process_packet(const ThermostatHelloPacket &packet) override;
  void process_packet(const ThermostatStateUploadPacket &packet) override;
  void process_packet(const ThermostatAASetRequestPacket &packet) override;
  void process_packet(const ZoneGetResponsePacket &packet) override;
  void process_packet(const ZoneSetRequestPacket &packet) override;
  void process_packet(const SetResponsePacket &packet) override;

  void handle_thermostat_state_download_request(const GetRequestPacket &packet) override;
  void handle_thermostat_ab_get_request(const GetRequestPacket &packet) override;

  void do_publish_();

 private:
  // Default climate_traits for MITP
  climate::ClimateTraits climate_traits_ = []() -> climate::ClimateTraits {
    climate::ClimateTraits ct = climate::ClimateTraits();

    ct.add_feature_flags(climate::CLIMATE_SUPPORTS_ACTION);
    ct.add_feature_flags(climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE);
    ct.set_visual_min_temperature(MITP_MIN_TEMP);
    ct.set_visual_max_temperature(MITP_MAX_TEMP);
    ct.set_visual_temperature_step(MITP_TEMPERATURE_STEP);

    return ct;
  }();

  // UARTComponent connected to heatpump
  const uart::UARTComponent &hp_uart_;
  // UART packet wrapper for heatpump
  HeatpumpBridge hp_bridge_;
  // UARTComponent connected to thermostat
  uart::UARTComponent *ts_uart_ = nullptr;
  // UART packet wrapper for heatpump
  std::unique_ptr<ThermostatBridge> ts_bridge_ = nullptr;

  // Are we connected to the heatpump?
  bool hp_connected_ = false;
  // Should we call publish on the next update?
  bool publish_on_update_ = false;
  // Are we still discovering information about the device?
  bool in_discovery_ = true;
  // Number of times update() has been called in discovery mode
  size_t discovery_updates_ = 0;

  optional<CapabilitiesResponsePacket> capabilities_cache_;
  bool capabilities_requested_ = false;
  // Have we received at least one RunState response?
  bool run_state_received_ = false;

#ifdef USE_MITP_FUNCTION_CODES
  // Function-code cache. Populated by process_packet(Functions{1,2}...) as
  // responses arrive. Merged, not replaced — Functions1 and Functions2 carry
  // disjoint code ranges. functions_requested_ gates the initial send from
  // update(); the received flags gate publish-when-complete logic.
  std::map<uint8_t, uint8_t> function_codes_;
  // Raw 15-byte payloads from the two halves, kept alongside the parsed map
  // so writes can round-trip unknown slots without zeroing them. Only valid
  // once functions_{1,2}_received_ are true.
  uint8_t function_codes_raw_1_[itp_packet::FUNCTION_CODES_PER_PACKET] = {};
  uint8_t function_codes_raw_2_[itp_packet::FUNCTION_CODES_PER_PACKET] = {};
  bool functions_requested_ = false;
  bool functions_1_received_ = false;
  bool functions_2_received_ = false;
#endif

// Time Source
#ifdef USE_TIME
  time::RealTimeClock *time_source_ = nullptr;
  bool time_sync_ = false;
#endif

  // Listener-sensors
  std::vector<MITPListener *> listeners_{};
  template<typename T> void alert_listeners_packet_(const T &packet) const {
    for (auto *listener : this->listeners_) {
      listener->process_packet(packet);
    }
  }
  void alert_listeners_internal_temp_(const bool using_internal) const {
    for (auto *listener : this->listeners_) {
      listener->using_internal_temperature(using_internal);
    }
  }
#ifdef USE_MITP_FUNCTION_CODES
  void alert_listeners_function_codes_() const {
    for (auto *listener : this->listeners_) {
      listener->function_codes_updated(function_codes_);
    }
  }
#endif

  // Temperature select extras
  struct TemperatureReport {
    float temperature = NAN;
    uint32_t timestamp = 0;  // From millis() (not actual time)
  };

  // Initialize to internal so this isn't undefined
  std::string selected_temperature_source_ = TEMPERATURE_SOURCE_INTERNAL;
  bool temperature_source_timeout_ = false;  // Has the current source timed out?
  std::map<std::string, TemperatureReport> temperature_reports_;
  uint32_t temperature_source_timeout_ms_ =
      420000;  // 7min default, some heat pumps revert on their own after 10min, some ~60seconds
  uint32_t temperature_source_echo_ms_ = 0;              // 0 = off by default
  uint32_t temperature_source_echo_last_timestamp_ = 0;  // Timestamp of last sent temperature

  // used to track whether to support/handle the enhanced MHK protocol packets
  bool enhanced_mhk_support_ = false;

  // Used to decide whether to alter temperatures when communicating with the MHK to correct fahrenheit values
  bool mhk_f_correction_ = false;

  // set to true when at least one zone switch is registered
  bool zones_enabled_ = false;

  // If enabled, switching modes will recall target mode's previous setpoint
  bool recall_setpoint_ = false;
  // Array stores a float setpoint for each climate mode up to DRY.
  std::array<float, MAX_RECALL_MODE_INDEX + 1> mode_recall_setpoints_ = {0.0f};

  MHKState mhk_state_;

  // Preferences
  void save_preferences_();
  void restore_preferences_();
  ESPPreferenceObject preferences_;
};

struct MITPPreferences {
  // Array stores a float setpoint for each climate mode up to DRY.
  std::array<float, MAX_RECALL_MODE_INDEX + 1> modeRecallSetpoints = {0.0f};
};

}  // namespace mitsubishi_itp
}  // namespace esphome
