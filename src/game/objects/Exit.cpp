#include "Exit.h"

Exit::Exit(const Vector2& position)
    : position(position), state(ExitState::Locked), escaped(false),
      lockedAttemptPending(false) {}

Vector2 Exit::getPosition() const {
  return position;
}

bool Exit::canInteract() const {
  return true;
}

void Exit::interact() {
  if (state == ExitState::Unlocked) {
    escaped = true;
  } else {
    lockedAttemptPending = true;
  }
}

void Exit::setUnlocked(bool unlocked) {
  state = unlocked ? ExitState::Unlocked : ExitState::Locked;
}

ExitState Exit::getState() const {
  return state;
}

bool Exit::hasEscaped() const {
  return escaped;
}

bool Exit::consumeLockedAttempt() {
  const bool pending = lockedAttemptPending;
  lockedAttemptPending = false;

  return pending;
}

void Exit::reset() {
  state = ExitState::Locked;
  escaped = false;
  lockedAttemptPending = false;
}

float Exit::getMinVisibleIntensity() const {
  return MIN_VISIBLE_INTENSITY;
}

float Exit::getMinInteractionIntensity() const {
  return MIN_INTERACTION_INTENSITY;
}
