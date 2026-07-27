#pragma once

#include "esphome/components/button/button.h"
#include "../mitsubishi_itp.h"

namespace esphome {
namespace mitsubishi_itp {

class MITPButton : public button::Button, public Component, public Parented<MitsubishiUART> {
 public:
  MITPButton() = default;
  using Parented<MitsubishiUART>::Parented;

 protected:
  virtual void press_action() override = 0;
};

class FilterResetButton : public MITPButton {
 protected:
  void press_action() override { this->parent_->reset_filter_status(); }
};

// Triggers a fresh Functions1 + Functions2 read. The function-code cache is
// otherwise populated only once per connect, so this is the way to observe a
// change made externally (e.g. via a wired remote) without rebooting.
// Only compiled when function codes are enabled (parent's refresh method is
// itself gated); final validation prevents this button being declared without
// the flag, so the class is never referenced when the guard is off.
#ifdef USE_MITP_FUNCTION_CODES
class RefreshFunctionCodesButton : public MITPButton {
 protected:
  void press_action() override { this->parent_->refresh_function_codes(); }
};
#endif

}  // namespace mitsubishi_itp
}  // namespace esphome
