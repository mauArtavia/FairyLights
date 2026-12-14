#include "TestSupport.h"
#include "game/objects/Exit.h"
#include "game/objects/RechargeCrystal.h"
#include "game/objects/Switch.h"

/*
 * Interactive object tests: Switch, Exit and RechargeCrystal, through
 * their public API (design document, Sections 3.3, 6 and 15).
 *
 * Rules that depend on Game, such as unlocking the exit from the switch or
 * telling a crystal whether the lantern needs a recharge, are covered by
 * the Game integration tests.
 */

namespace {

const Vector2 POSITION{3.5f, 2.5f};

// --- Switch --------------------------------------------------------------

void switchInitialState(test::TestContext& t) {
  const Switch roomSwitch(POSITION);

  FL_CHECK(t, roomSwitch.getState() == SwitchState::Inactive);
  FL_CHECK_EQ(t, roomSwitch.getPosition().x, POSITION.x);
  FL_CHECK_EQ(t, roomSwitch.getPosition().y, POSITION.y);
  FL_CHECK(t, roomSwitch.canInteract());
}

void switchToggles(test::TestContext& t) {
  Switch roomSwitch(POSITION);

  roomSwitch.interact();
  FL_CHECK(t, roomSwitch.getState() == SwitchState::Active);
  FL_CHECK(t, roomSwitch.canInteract());

  roomSwitch.interact();
  FL_CHECK(t, roomSwitch.getState() == SwitchState::Inactive);

  roomSwitch.interact();
  FL_CHECK(t, roomSwitch.getState() == SwitchState::Active);
}

void switchRequiresLight(test::TestContext& t) {
  const Switch roomSwitch(POSITION);

  FL_CHECK_EQ(t, roomSwitch.getMinVisibleIntensity(), 0.15f);
  FL_CHECK_EQ(t, roomSwitch.getMinInteractionIntensity(), 0.25f);
  FL_CHECK_EQ(t, roomSwitch.getMinVisibleIntensity(),
              InteractiveObject::STANDARD_VISIBLE_INTENSITY);
}

void switchReset(test::TestContext& t) {
  Switch roomSwitch(POSITION);

  roomSwitch.interact();
  roomSwitch.reset();
  FL_CHECK(t, roomSwitch.getState() == SwitchState::Inactive);

  roomSwitch.reset();
  FL_CHECK(t, roomSwitch.getState() == SwitchState::Inactive);
}

// --- Exit ----------------------------------------------------------------

void exitInitialState(test::TestContext& t) {
  Exit exit(POSITION);

  FL_CHECK(t, exit.getState() == ExitState::Locked);
  FL_CHECK(t, !exit.hasEscaped());
  FL_CHECK(t, !exit.consumeLockedAttempt());
  FL_CHECK(t, exit.canInteract());
  FL_CHECK_EQ(t, exit.getPosition().x, POSITION.x);
  FL_CHECK_EQ(t, exit.getPosition().y, POSITION.y);
}

void exitLightRequirements(test::TestContext& t) {
  const Exit exit(POSITION);

  // Seen with standard light, but usable in darkness (Section 3.3).
  FL_CHECK_EQ(t, exit.getMinVisibleIntensity(), 0.15f);
  FL_CHECK_EQ(t, exit.getMinInteractionIntensity(), 0.0f);
}

void lockedExitReportsAttemptOnce(test::TestContext& t) {
  Exit exit(POSITION);

  exit.interact();
  FL_CHECK(t, !exit.hasEscaped());
  FL_CHECK(t, exit.getState() == ExitState::Locked);
  FL_CHECK(t, exit.consumeLockedAttempt());
  FL_CHECK(t, !exit.consumeLockedAttempt());

  exit.interact();
  exit.interact();
  FL_CHECK(t, exit.consumeLockedAttempt());
  FL_CHECK(t, !exit.consumeLockedAttempt());
}

void unlockedExitAllowsEscape(test::TestContext& t) {
  Exit exit(POSITION);

  exit.setUnlocked(true);
  FL_CHECK(t, exit.getState() == ExitState::Unlocked);
  FL_CHECK(t, !exit.hasEscaped());

  exit.interact();
  FL_CHECK(t, exit.hasEscaped());
  FL_CHECK(t, !exit.consumeLockedAttempt());
}

void exitCanBeLockedAgain(test::TestContext& t) {
  Exit exit(POSITION);

  exit.setUnlocked(true);
  exit.setUnlocked(false);
  FL_CHECK(t, exit.getState() == ExitState::Locked);

  exit.interact();
  FL_CHECK(t, !exit.hasEscaped());
  FL_CHECK(t, exit.consumeLockedAttempt());

  // Repeating the same state changes nothing.
  exit.setUnlocked(false);
  FL_CHECK(t, exit.getState() == ExitState::Locked);
  exit.setUnlocked(true);
  exit.setUnlocked(true);
  FL_CHECK(t, exit.getState() == ExitState::Unlocked);
}

void exitReset(test::TestContext& t) {
  Exit escaped(POSITION);
  escaped.setUnlocked(true);
  escaped.interact();
  escaped.reset();

  FL_CHECK(t, escaped.getState() == ExitState::Locked);
  FL_CHECK(t, !escaped.hasEscaped());

  Exit attempted(POSITION);
  attempted.interact();
  attempted.reset();

  FL_CHECK(t, !attempted.consumeLockedAttempt());
  FL_CHECK(t, attempted.getState() == ExitState::Locked);
}

// --- RechargeCrystal -----------------------------------------------------

void crystalTypesAndFractions(test::TestContext& t) {
  // Section 6.1.
  struct Expected {
      CrystalType type;
      float fraction;
  };

  const Expected types[] = {{CrystalType::Green, 0.10f},
                            {CrystalType::Blue, 0.25f},
                            {CrystalType::Yellow, 0.50f},
                            {CrystalType::Red, 0.75f},
                            {CrystalType::Purple, 1.0f}};

  for (const Expected& expected : types) {
    const RechargeCrystal crystal(POSITION, expected.type);
    FL_CHECK(t, crystal.getType() == expected.type);
    FL_CHECK_EQ(t, crystal.getRecoveryFraction(), expected.fraction);
  }
}

void crystalInitialState(test::TestContext& t) {
  RechargeCrystal crystal(POSITION, CrystalType::Blue);

  FL_CHECK(t, crystal.isAvailable());
  FL_CHECK(t, !crystal.consumeCollection());
  FL_CHECK_EQ(t, crystal.getPosition().x, POSITION.x);
  FL_CHECK_EQ(t, crystal.getPosition().y, POSITION.y);

  // Until told otherwise, no recharge is needed.
  FL_CHECK(t, !crystal.canInteract());
}

void crystalNeedsNoLight(test::TestContext& t) {
  const RechargeCrystal crystal(POSITION, CrystalType::Green);

  FL_CHECK_EQ(t, crystal.getMinVisibleIntensity(), 0.0f);
  FL_CHECK_EQ(t, crystal.getMinInteractionIntensity(), 0.0f);
}

void crystalNotConsumedWithoutRechargeNeed(test::TestContext& t) {
  RechargeCrystal crystal(POSITION, CrystalType::Purple);

  crystal.setRechargeNeeded(false);
  FL_CHECK(t, !crystal.canInteract());

  crystal.interact();
  FL_CHECK(t, crystal.isAvailable());
  FL_CHECK(t, !crystal.consumeCollection());

  // Withdrawing the need again disables it.
  crystal.setRechargeNeeded(true);
  FL_CHECK(t, crystal.canInteract());
  crystal.setRechargeNeeded(false);
  FL_CHECK(t, !crystal.canInteract());
  crystal.interact();
  FL_CHECK(t, crystal.isAvailable());
}

void crystalIsCollectedOnce(test::TestContext& t) {
  RechargeCrystal crystal(POSITION, CrystalType::Yellow);
  crystal.setRechargeNeeded(true);

  crystal.interact();
  FL_CHECK(t, !crystal.isAvailable());
  FL_CHECK(t, !crystal.canInteract());

  // The collection is reported exactly once.
  FL_CHECK(t, crystal.consumeCollection());
  FL_CHECK(t, !crystal.consumeCollection());

  // A collected crystal cannot be used again, even if a recharge is needed.
  crystal.setRechargeNeeded(true);
  FL_CHECK(t, !crystal.canInteract());
  crystal.interact();
  FL_CHECK(t, !crystal.consumeCollection());
}

void crystalReset(test::TestContext& t) {
  RechargeCrystal collected(POSITION, CrystalType::Red);
  collected.setRechargeNeeded(true);
  collected.interact();
  collected.consumeCollection();
  collected.reset();

  FL_CHECK(t, collected.isAvailable());
  FL_CHECK(t, collected.canInteract());
  collected.interact();
  FL_CHECK(t, collected.consumeCollection());

  // A collection not yet reported is discarded by reset().
  RechargeCrystal pending(POSITION, CrystalType::Green);
  pending.setRechargeNeeded(true);
  pending.interact();
  pending.reset();

  FL_CHECK(t, pending.isAvailable());
  FL_CHECK(t, !pending.consumeCollection());
}

} // namespace

int main(int argc, char** argv) {
  return test::runTests(
      "InteractiveObjects",
      {{"switchInitialState", switchInitialState},
       {"switchToggles", switchToggles},
       {"switchRequiresLight", switchRequiresLight},
       {"switchReset", switchReset},
       {"exitInitialState", exitInitialState},
       {"exitLightRequirements", exitLightRequirements},
       {"lockedExitReportsAttemptOnce", lockedExitReportsAttemptOnce},
       {"unlockedExitAllowsEscape", unlockedExitAllowsEscape},
       {"exitCanBeLockedAgain", exitCanBeLockedAgain},
       {"exitReset", exitReset},
       {"crystalTypesAndFractions", crystalTypesAndFractions},
       {"crystalInitialState", crystalInitialState},
       {"crystalNeedsNoLight", crystalNeedsNoLight},
       {"crystalNotConsumedWithoutRechargeNeed",
        crystalNotConsumedWithoutRechargeNeed},
       {"crystalIsCollectedOnce", crystalIsCollectedOnce},
       {"crystalReset", crystalReset}},
      argc, argv);
}
