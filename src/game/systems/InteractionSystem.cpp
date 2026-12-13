#include "InteractionSystem.h"

#include "../Log.h"

#include <cmath>
#include <utility>

void InteractionSystem::addObject(std::unique_ptr<InteractiveObject> object) {
  if (object == nullptr) { return; }

  objects.push_back(std::move(object));
}

bool InteractionSystem::tryInteract(const Vector2& playerPosition,
                                    const LightQuery& lightIntensityAt) {
  /*
   * Distances are compared squared to avoid unnecessary square roots.
   */
  constexpr float RANGE_SQUARED = INTERACTION_RANGE * INTERACTION_RANGE;

  InteractiveObject* closestObject = nullptr;
  float closestDistanceSquared = 0.0f;

  for (const std::unique_ptr<InteractiveObject>& object : objects) {
    const Vector2 objectPosition = object->getPosition();

    const float dx = objectPosition.x - playerPosition.x;
    const float dy = objectPosition.y - playerPosition.y;

    const float distanceSquared = dx * dx + dy * dy;

    if (distanceSquared > RANGE_SQUARED) { continue; }

    /*
     * Objects that cannot be interacted with are skipped entirely, so
     * they never block the selection of another valid object. The range
     * is checked first so only objects within reach are logged.
     */
    if (!object->canInteract()) {
      FL_LOG_DEBUG("Interaction", "Skipped object at ("
                                      << objectPosition.x << ", "
                                      << objectPosition.y << "): unavailable.");
      continue;
    }

    /*
     * The light check runs last: it is the most expensive condition and
     * objects that need no light skip the query entirely. An empty query
     * is treated as darkness.
     */
    const float minIntensity = object->getMinInteractionIntensity();

    if (minIntensity > 0.0f) {
      const float intensity =
          lightIntensityAt ? lightIntensityAt(objectPosition) : 0.0f;

      if (intensity < minIntensity) {
        FL_LOG_DEBUG("Interaction", "Skipped object at ("
                                        << objectPosition.x << ", "
                                        << objectPosition.y << "): light "
                                        << std::setprecision(2) << intensity
                                        << " < " << minIntensity << ".");
        continue;
      }
    }

    /*
     * On equal distances the object registered first is kept, so the
     * selection is deterministic.
     */
    if (closestObject == nullptr || distanceSquared < closestDistanceSquared) {
      closestObject = object.get();
      closestDistanceSquared = distanceSquared;
    }
  }

  if (closestObject == nullptr) {
    FL_LOG_DEBUG("Interaction", "No eligible object in range.");
    return false;
  }

  FL_LOG_DEBUG("Interaction", "Selected object at ("
                                  << closestObject->getPosition().x << ", "
                                  << closestObject->getPosition().y
                                  << "), distance " << std::setprecision(2)
                                  << std::sqrt(closestDistanceSquared) << ".");

  closestObject->interact();

  return true;
}
