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
     * true for this object.
     */
    virtual void interact() = 0;
};

#endif // FAIRY_LIGHTS_INTERACTIVE_OBJECT_H
