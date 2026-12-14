#include "TestSupport.h"
#include "game/systems/InteractionSystem.h"

#include <memory>
#include <vector>

/*
 * InteractionSystem tests: object selection by distance, availability and
 * light requirements.
 *
 * InteractionSystem only depends on the InteractiveObject interface and a
 * light query, so the tests use a minimal object implementing that public
 * interface and a light query function. No SDL is involved.
 */

namespace {

/**
 * @brief Interaction range from the InteractionSystem documentation. The
 * constant itself is private.
 */
constexpr float INTERACTION_RANGE = 0.85f;

/**
 * @brief Minimal InteractiveObject that counts its interactions.
 */
class TestObject : public InteractiveObject {
  public:
    TestObject(const Vector2& position, bool available, float minLight)
        : position(position), available(available), minLight(minLight) {}

    Vector2 getPosition() const override {
      return position;
    }

    bool canInteract() const override {
      return available;
    }

    void interact() override {
      ++interactions;
    }

    float getMinInteractionIntensity() const override {
      return minLight;
    }

    int interactions = 0;

  private:
    Vector2 position;
    bool available;
    float minLight;
};

/**
 * @brief Adds a test object and keeps a non-owning pointer to inspect it.
 */
TestObject* addObject(InteractionSystem& system, const Vector2& position,
                      bool available = true, float minLight = 0.0f) {
  auto object = std::make_unique<TestObject>(position, available, minLight);
  TestObject* pointer = object.get();
  system.addObject(std::move(object));
  return pointer;
}

/**
 * @brief Light query returning the same intensity everywhere.
 */
InteractionSystem::LightQuery uniformLight(float intensity) {
  return [intensity](const Vector2&) { return intensity; };
}

const Vector2 PLAYER{2.0f, 2.0f};

void noObjects(test::TestContext& t) {
  InteractionSystem system;
  FL_CHECK(t, !system.tryInteract(PLAYER, uniformLight(1.0f)));
}

void nullObjectIsIgnored(test::TestContext& t) {
  InteractionSystem system;
  system.addObject(nullptr);
  FL_CHECK(t, !system.tryInteract(PLAYER, uniformLight(1.0f)));

  TestObject* object = addObject(system, PLAYER);
  FL_CHECK(t, system.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, object->interactions, 1);
}

void selectsClosestObject(test::TestContext& t) {
  InteractionSystem system;
  TestObject* farther = addObject(system, Vector2{2.5f, 2.0f});
  TestObject* closer = addObject(system, Vector2{2.0f, 2.3f});
  TestObject* middle = addObject(system, Vector2{1.6f, 2.0f});

  FL_CHECK(t, system.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, closer->interactions, 1);
  FL_CHECK_EQ(t, middle->interactions, 0);
  FL_CHECK_EQ(t, farther->interactions, 0);
}

void interactsWithOneObjectPerCall(test::TestContext& t) {
  InteractionSystem system;
  TestObject* first = addObject(system, Vector2{2.2f, 2.0f});
  TestObject* second = addObject(system, Vector2{2.0f, 2.4f});

  FL_CHECK(t, system.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK(t, system.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, first->interactions + second->interactions, 2);
  FL_CHECK_EQ(t, first->interactions, 2);
}

void rejectsObjectsOutOfRange(test::TestContext& t) {
  InteractionSystem system;
  TestObject* outside = addObject(system, Vector2{2.0f + 0.86f, 2.0f});
  TestObject* diagonal = addObject(system, Vector2{2.61f, 2.61f});

  FL_CHECK(t, !system.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, outside->interactions, 0);
  FL_CHECK_EQ(t, diagonal->interactions, 0);
}

void acceptsObjectsAtRangeLimit(test::TestContext& t) {
  /*
   * From the origin, the distance is exactly INTERACTION_RANGE, with no
   * rounding from the subtraction, so the limit itself is tested.
   */
  const Vector2 origin{0.0f, 0.0f};

  InteractionSystem limit;
  TestObject* atLimit = addObject(limit, Vector2{INTERACTION_RANGE, 0.0f});
  FL_CHECK(t, limit.tryInteract(origin, uniformLight(1.0f)));
  FL_CHECK_EQ(t, atLimit->interactions, 1);

  InteractionSystem vertical;
  TestObject* below = addObject(vertical, Vector2{0.0f, -INTERACTION_RANGE});
  FL_CHECK(t, vertical.tryInteract(origin, uniformLight(1.0f)));
  FL_CHECK_EQ(t, below->interactions, 1);

  InteractionSystem diagonal;
  TestObject* inside = addObject(diagonal, Vector2{2.6f, 2.6f});
  FL_CHECK(t, diagonal.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, inside->interactions, 1);
}

void respectsLightThreshold(test::TestContext& t) {
  InteractionSystem system;
  TestObject* object = addObject(system, PLAYER, true, 0.25f);

  FL_CHECK(t, !system.tryInteract(PLAYER, uniformLight(0.0f)));
  FL_CHECK(t, !system.tryInteract(PLAYER, uniformLight(0.2499f)));
  FL_CHECK_EQ(t, object->interactions, 0);

  FL_CHECK(t, system.tryInteract(PLAYER, uniformLight(0.25f)));
  FL_CHECK(t, system.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, object->interactions, 2);
}

void lightQueryUsesObjectPosition(test::TestContext& t) {
  InteractionSystem system;
  const Vector2 objectPosition{2.3f, 1.8f};
  addObject(system, objectPosition, true, 0.25f);

  std::vector<Vector2> queried;
  const InteractionSystem::LightQuery query = [&queried](const Vector2& at) {
    queried.push_back(at);
    return 1.0f;
  };

  FL_CHECK(t, system.tryInteract(PLAYER, query));
  FL_CHECK_EQ(t, queried.size(), std::size_t{1});
  if (queried.size() == 1) {
    FL_CHECK_EQ(t, queried[0].x, objectPosition.x);
    FL_CHECK_EQ(t, queried[0].y, objectPosition.y);
  }
}

void objectsWithoutLightRequirementIgnoreDarkness(test::TestContext& t) {
  InteractionSystem system;
  TestObject* object = addObject(system, PLAYER, true, 0.0f);

  int queries = 0;
  const InteractionSystem::LightQuery dark = [&queries](const Vector2&) {
    ++queries;
    return 0.0f;
  };

  FL_CHECK(t, system.tryInteract(PLAYER, dark));
  FL_CHECK_EQ(t, object->interactions, 1);
  // Documented: the query is only called for objects that require light.
  FL_CHECK_EQ(t, queries, 0);
}

void emptyLightQueryMeansDarkness(test::TestContext& t) {
  InteractionSystem needsLight;
  TestObject* lit = addObject(needsLight, PLAYER, true, 0.25f);
  FL_CHECK(t, !needsLight.tryInteract(PLAYER, InteractionSystem::LightQuery{}));
  FL_CHECK_EQ(t, lit->interactions, 0);

  InteractionSystem noLight;
  TestObject* dark = addObject(noLight, PLAYER, true, 0.0f);
  FL_CHECK(t, noLight.tryInteract(PLAYER, InteractionSystem::LightQuery{}));
  FL_CHECK_EQ(t, dark->interactions, 1);
}

void skipsUnavailableObjects(test::TestContext& t) {
  InteractionSystem system;
  TestObject* unavailable = addObject(system, PLAYER, false);

  FL_CHECK(t, !system.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, unavailable->interactions, 0);
}

void ineligibleCloserObjectDoesNotBlock(test::TestContext& t) {
  // A closer unavailable object.
  InteractionSystem unavailableCase;
  TestObject* unavailable = addObject(unavailableCase, PLAYER, false);
  TestObject* reachable = addObject(unavailableCase, Vector2{2.5f, 2.0f});

  FL_CHECK(t, unavailableCase.tryInteract(PLAYER, uniformLight(1.0f)));
  FL_CHECK_EQ(t, unavailable->interactions, 0);
  FL_CHECK_EQ(t, reachable->interactions, 1);

  // A closer object without enough light.
  InteractionSystem darkCase;
  const Vector2 darkPosition{2.1f, 2.0f};
  TestObject* unlit = addObject(darkCase, darkPosition, true, 0.25f);
  TestObject* exit = addObject(darkCase, Vector2{2.0f, 2.6f}, true, 0.0f);

  const InteractionSystem::LightQuery darkOnlyThere =
      [darkPosition](const Vector2& at) {
        return at.x == darkPosition.x && at.y == darkPosition.y ? 0.0f : 1.0f;
      };

  FL_CHECK(t, darkCase.tryInteract(PLAYER, darkOnlyThere));
  FL_CHECK_EQ(t, unlit->interactions, 0);
  FL_CHECK_EQ(t, exit->interactions, 1);
}

void noEligibleObject(test::TestContext& t) {
  InteractionSystem system;
  TestObject* unavailable = addObject(system, PLAYER, false);
  TestObject* unlit = addObject(system, Vector2{2.2f, 2.0f}, true, 0.5f);
  TestObject* distant = addObject(system, Vector2{4.0f, 4.0f});

  FL_CHECK(t, !system.tryInteract(PLAYER, uniformLight(0.3f)));
  FL_CHECK_EQ(t, unavailable->interactions, 0);
  FL_CHECK_EQ(t, unlit->interactions, 0);
  FL_CHECK_EQ(t, distant->interactions, 0);
}

} // namespace

int main(int argc, char** argv) {
  return test::runTests(
      "InteractionSystem",
      {{"noObjects", noObjects},
       {"nullObjectIsIgnored", nullObjectIsIgnored},
       {"selectsClosestObject", selectsClosestObject},
       {"interactsWithOneObjectPerCall", interactsWithOneObjectPerCall},
       {"rejectsObjectsOutOfRange", rejectsObjectsOutOfRange},
       {"acceptsObjectsAtRangeLimit", acceptsObjectsAtRangeLimit},
       {"respectsLightThreshold", respectsLightThreshold},
       {"lightQueryUsesObjectPosition", lightQueryUsesObjectPosition},
       {"objectsWithoutLightRequirementIgnoreDarkness",
        objectsWithoutLightRequirementIgnoreDarkness},
       {"emptyLightQueryMeansDarkness", emptyLightQueryMeansDarkness},
       {"skipsUnavailableObjects", skipsUnavailableObjects},
       {"ineligibleCloserObjectDoesNotBlock",
        ineligibleCloserObjectDoesNotBlock},
       {"noEligibleObject", noEligibleObject}},
      argc, argv);
}
