#ifndef FAIRY_LIGHTS_INTERACTION_SYSTEM_H
#define FAIRY_LIGHTS_INTERACTION_SYSTEM_H

#include "../Vector2.h"
#include "../objects/InteractiveObject.h"

#include <memory>
#include <vector>

/**
 * @class InteractionSystem
 * @brief Manages interactive objects and resolves player interactions.
 *
 * The system owns every registered InteractiveObject. When the player
 * requests an interaction, it selects the closest object within range
 * that currently accepts interaction and triggers it.
 *
 * The system is independent from SDL and from the Game class: it only
 * works with world coordinates.
 */
class InteractionSystem {
  public:
    /**
     * @brief Registers an interactive object and takes ownership of it.
     *
     * Null pointers are ignored.
     *
     * @param object Object to register.
     */
    void addObject(std::unique_ptr<InteractiveObject> object);

    /**
     * @brief Attempts to interact with the closest valid object.
     *
     * Objects outside the interaction range, or whose canInteract()
     * returns false, are skipped. A closer object that cannot be
     * interacted with never blocks a farther valid one in range.
     *
     * @param playerPosition Player position in world coordinates.
     * @return true if an object was interacted with, false otherwise.
     */
    bool tryInteract(const Vector2& playerPosition);

  private:
    /**
     * @brief Objects owned by the system.
     */
    std::vector<std::unique_ptr<InteractiveObject>> objects;

    /**
     * @brief Maximum interaction distance, in world units.
     */
    static constexpr float INTERACTION_RANGE = 0.85f;
};

#endif // FAIRY_LIGHTS_INTERACTION_SYSTEM_H
