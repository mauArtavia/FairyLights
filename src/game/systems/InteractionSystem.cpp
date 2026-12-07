#include "InteractionSystem.h"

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
    /*
     * Objects that cannot be interacted with are skipped entirely, so
     * they never block the selection of another valid object.
     */
    if (!object->canInteract()) { continue; }

    const Vector2 objectPosition = object->getPosition();

    const float dx = objectPosition.x - playerPosition.x;
    const float dy = objectPosition.y - playerPosition.y;

    const float distanceSquared = dx * dx + dy * dy;

    if (distanceSquared > RANGE_SQUARED) { continue; }

    /*
     * The light check runs last: it is the most expensive condition and
     * objects that need no light skip the query entirely.
     */
    const float minIntensity = object->getMinInteractionIntensity();

    if (minIntensity > 0.0f &&
        (!lightIntensityAt ||
         lightIntensityAt(objectPosition) < minIntensity)) {
      continue;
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

  if (closestObject == nullptr) { return false; }

  closestObject->interact();

  return true;
}
