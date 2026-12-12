#ifndef FAIRY_LIGHTS_EXIT_H
#define FAIRY_LIGHTS_EXIT_H

#include "../Vector2.h"
#include "InteractiveObject.h"

/**
 * @enum ExitState
 * @brief Possible states of an Exit.
 */
enum class ExitState { Locked, Unlocked };

/**
 * @class Exit
 * @brief Room exit the player escapes through by interacting with it.
 *
 * The exit starts Locked. It does not decide when it becomes unlocked:
 * an external coordinator (currently Game) calls setUnlocked() based
 * on the state of the room mechanisms.
 *
 * Interacting with an unlocked exit marks the player as escaped.
 * Interacting with a locked exit registers a failed attempt so the
 * game can give feedback, but never lets the player escape.
 */
class Exit : public InteractiveObject {
  public:
    /**
     * @brief Constructs a locked exit at the given world position.
     *
     * @param position Exit position in world coordinates.
     */
    explicit Exit(const Vector2& position);

    /**
     * @brief Returns the exit position in world coordinates.
     */
    Vector2 getPosition() const override;

    /**
     * @brief Indicates whether the exit accepts interaction.
     *
     * Always true, even while locked, so the player receives feedback
     * when trying to use a locked exit.
     */
    bool canInteract() const override;

    /**
     * @brief Escapes if the exit is unlocked; otherwise registers a
     * failed attempt.
     */
    void interact() override;

    /**
     * @brief Locks or unlocks the exit.
     *
     * @param unlocked true to unlock the exit, false to lock it.
     */
    void setUnlocked(bool unlocked);

    /**
     * @brief Returns the current state of the exit.
     */
    ExitState getState() const;

    /**
     * @brief Indicates whether the player has escaped through the exit.
     */
    bool hasEscaped() const;

    /**
     * @brief Reports and clears a pending interaction with the locked
     * exit.
     *
     * @return true if the player tried to use the exit while it was
     * locked since the last call, false otherwise.
     */
    bool consumeLockedAttempt();

    /**
     * @brief Restores the initial state set by the constructor.
     *
     * The exit becomes Locked, the player is no longer marked as
     * escaped and any pending locked attempt is discarded.
     */
    void reset();

    /**
     * @brief Requires the standard light level to be visible.
     */
    float getMinVisibleIntensity() const override;

    /**
     * @brief Light level required to interact.
     *
     * The exit can be used even while it is hidden in the dark.
     */
    float getMinInteractionIntensity() const override;

    /**
     * @brief Light intensity required for the exit to be visible.
     */
    static constexpr float MIN_VISIBLE_INTENSITY = STANDARD_VISIBLE_INTENSITY;

    /**
     * @brief Light intensity required to interact with the exit.
     */
    static constexpr float MIN_INTERACTION_INTENSITY = 0.0f;

  private:
    /**
     * @brief Exit position in world coordinates.
     */
    Vector2 position;

    /**
     * @brief Current lock state of the exit.
     */
    ExitState state;

    /**
     * @brief Whether the player has escaped through the exit.
     */
    bool escaped;

    /**
     * @brief Whether a locked interaction is waiting to be reported.
     */
    bool lockedAttemptPending;
};

#endif // FAIRY_LIGHTS_EXIT_H
