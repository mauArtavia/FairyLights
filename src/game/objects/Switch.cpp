#include "Switch.h"

#include "../Log.h"

Switch::Switch(const Vector2& position)
    : position(position), state(SwitchState::Inactive) {}

Vector2 Switch::getPosition() const {
  return position;
}

bool Switch::canInteract() const {
  return true;
}

void Switch::interact() {
  state = state == SwitchState::Inactive ? SwitchState::Active
                                         : SwitchState::Inactive;

  FL_LOG_DEBUG("Switch",
               (state == SwitchState::Active ? "Inactive -> Active."
                                             : "Active -> Inactive."));
}

SwitchState Switch::getState() const {
  return state;
}

void Switch::reset() {
  state = SwitchState::Inactive;

  FL_LOG_DEBUG("Switch", "Reset: Inactive.");
}

float Switch::getMinVisibleIntensity() const {
  return MIN_VISIBLE_INTENSITY;
}

float Switch::getMinInteractionIntensity() const {
  return MIN_INTERACTION_INTENSITY;
}
