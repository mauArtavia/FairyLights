#ifndef FAIRY_LIGHTS_SWITCH_H
#define FAIRY_LIGHTS_SWITCH_H

#include "../Vector2.h"
#include "InteractiveObject.h"

/**
 * @enum SwitchState
 * @brief Possible states of a Switch.
 */
enum class SwitchState { Inactive, Active };

/**
 * @class Switch
 * @brief Environment switch that toggles between two states.
 *
 * Each interaction alternates the switch between Inactive and Active.
 * The switch starts Inactive. It holds no lighting conditions or
 * mechanism logic; those will be introduced by later tasks.
 */
class Switch : public InteractiveObject {
  public:
    /**
     * @brief Constructs an inactive switch at the given world position.
     *
     * @param position Switch position in world coordinates.
     */
    explicit Switch(const Vector2& position);

    /**
     * @brief Returns the switch position in world coordinates.
     */
    Vector2 getPosition() const override;

    /**
     * @brief Indicates whether the switch accepts interaction.
     *
     * @return Always true in the current prototype.
     */
    bool canInteract() const override;

    /**
     * @brief Toggles the switch between Inactive and Active.
     */
    void interact() override;

    /**
     * @brief Returns the current state of the switch.
     */
    SwitchState getState() const;

    /**
     * @brief Restores the initial state set by the constructor: Inactive.
     */
    void reset();

    /**
     * @brief Requires the standard light level to be visible.
     */
    float getMinVisibleIntensity() const override;

    /**
     * @brief Light level required to interact.
     *
     * A standard switch must be clearly lit to be operated.
     */
    float getMinInteractionIntensity() const override;

    /**
     * @brief Light intensity required for the switch to be visible.
     */
    static constexpr float MIN_VISIBLE_INTENSITY = STANDARD_VISIBLE_INTENSITY;

    /**
     * @brief Light intensity required to interact with the switch.
     */
    static constexpr float MIN_INTERACTION_INTENSITY = 0.25f;

  private:
    /**
     * @brief Switch position in world coordinates.
     */
    Vector2 position;

    /**
     * @brief Current state of the switch.
     */
    SwitchState state;
};

#endif // FAIRY_LIGHTS_SWITCH_H
