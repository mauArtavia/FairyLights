#include "Switch.h"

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
}

SwitchState Switch::getState() const {
  return state;
}
