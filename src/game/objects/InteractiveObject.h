#ifndef FAIRY_LIGHTS_INTERACTIVE_OBJECT_H
#define FAIRY_LIGHTS_INTERACTIVE_OBJECT_H

#include "../Vector2.h"

/**
 * @class InteractiveObject
 * @brief Abstract interface for environment objects the player can use.
 *
 * Concrete objects (switches, doors, mechanisms...) implement this
 * interface and are registered in the InteractionSystem, which decides
 * when and which object receives an interaction request.
 *
 * Implementations should not depend on SDL or on the Game class.
 */
class InteractiveObject {
  public:
    /**
     * @brief Allows derived objects to be destroyed through this interface.
     */
    virtual ~InteractiveObject() = default;

    /**
     * @brief Returns the position of the object in world coordinates.
     *
     * @return Object position, in world units.
     */
    virtual Vector2 getPosition() const = 0;

    /**
     * @brief Indicates whether the object currently accepts interaction.
     *
     * An object that returns false is ignored by the InteractionSystem
     * and never prevents a different valid object from being selected.
     *
     * @return true if interact() may be called, false otherwise.
     */
    virtual bool canInteract() const = 0;

    /**
     * @brief Performs the object's interaction.
     *
     * Only called by the InteractionSystem after canInteract() returned
     * true and the object's light requirement for interaction was met.
     */
    virtual void interact() = 0;

    /**
     * @brief Minimum light intensity required for the object to be visible.
     *
     * Visibility only affects rendering: hidden objects keep existing and
     * keep their state. Intensities are normalized to [0, 1].
     *
     * @return 0.0f by default, meaning always visible.
     */
    virtual float getMinVisibleIntensity() const {
      return 0.0f;
    }

    /**
     * @brief Minimum light intensity required to interact with the object.
     *
     * Independent from the visibility requirement and from canInteract().
     *
     * @return 0.0f by default, meaning no light is required.
     */
    virtual float getMinInteractionIntensity() const {
      return 0.0f;
    }

    /**
     * @brief Standard visibility threshold for objects that are only seen
     * when lit.
     */
    static constexpr float STANDARD_VISIBLE_INTENSITY = 0.15f;
};

#endif // FAIRY_LIGHTS_INTERACTIVE_OBJECT_H
