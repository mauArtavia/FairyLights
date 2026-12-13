#include "Exit.h"

#include "../Log.h"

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
    FL_LOG_DEBUG("Exit", "Escaped.");
  } else {
    lockedAttemptPending = true;
    FL_LOG_DEBUG("Exit", "Locked attempt.");
  }
}

void Exit::setUnlocked(bool unlocked) {
  const ExitState newState = unlocked ? ExitState::Unlocked : ExitState::Locked;

  /*
   * Game calls this every frame, so only actual changes are logged.
   */
  if (newState != state) {
    FL_LOG_DEBUG("Exit", (unlocked ? "Unlocked." : "Locked."));
  }

  state = newState;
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

  FL_LOG_DEBUG("Exit", "Reset: Locked.");
}

float Exit::getMinVisibleIntensity() const {
  return MIN_VISIBLE_INTENSITY;
}

float Exit::getMinInteractionIntensity() const {
  return MIN_INTERACTION_INTENSITY;
}
