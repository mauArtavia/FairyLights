#ifndef FAIRY_LIGHTS_INTERACTION_SYSTEM_H
#define FAIRY_LIGHTS_INTERACTION_SYSTEM_H

#include "../Vector2.h"
#include "../objects/InteractiveObject.h"

#include <functional>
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
 * The system is independent from SDL, from the Game class and from the
 * LightingSystem: it only works with world coordinates, and receives
 * light information through a query function supplied by the caller.
 */
class InteractionSystem {
  public:
    /**
     * @brief Returns the light intensity, in [0, 1], at a world position.
     */
    using LightQuery = std::function<float(const Vector2&)>;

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
     * An object is eligible when canInteract() returns true, it lies
     * within the interaction range and the light at its position meets
     * getMinInteractionIntensity(). Ineligible objects are skipped, so a
     * closer object that does not meet its conditions never blocks a
     * farther eligible one in range.
     *
     * @param playerPosition Player position in world coordinates.
     * @param lightIntensityAt Light intensity query for world positions.
     * It is only called for objects that require light to interact; an
     * empty query is treated as darkness.
     * @return true if an object was interacted with, false otherwise.
     */
    bool tryInteract(const Vector2& playerPosition,
                     const LightQuery& lightIntensityAt);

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
