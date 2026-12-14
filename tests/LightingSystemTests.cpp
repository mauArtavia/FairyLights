#include "TestSupport.h"
#include "game/systems/LightingSystem.h"

#include <algorithm>
#include <cmath>
#include <limits>

/*
 * LightingSystem tests: the analytical light queries (design document,
 * Sections 4 and 14.2).
 *
 * The system is never initialized, so no SDL renderer or window is
 * created. Without initialize() its rendering area is empty: update()
 * moves the light and sets its intensity, and getLightIntensity() answers
 * queries, but no overlay pixels exist. The overlay itself needs a
 * renderer and is covered by the Game integration tests.
 */

namespace {

/**
 * @brief Light radius from Section 14.2. LightingSystem keeps it private.
 */
constexpr float LIGHT_RADIUS = 160.0f;

constexpr double TOLERANCE = 1e-6;

/**
 * @brief The functional light model: intensity * (1 - smoothstep(d / r)).
 */
double expectedIntensity(double sourceIntensity, double distance) {
  const double t = std::clamp(distance / LIGHT_RADIUS, 0.0, 1.0);
  return sourceIntensity * (1.0 - t * t * (3.0 - 2.0 * t));
}

LightingSystem lightAt(float x, float y, float intensity) {
  LightingSystem lighting;
  lighting.update(x, y, intensity);
  return lighting;
}

void intensityAtSource(test::TestContext& t) {
  const float intensities[] = {1.0f, 0.65f, 0.2f, 0.01f};

  for (float intensity : intensities) {
    const LightingSystem lighting = lightAt(400.0f, 300.0f, intensity);
    FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{400.0f, 300.0f}),
                intensity);
  }
}

void intensityDecreasesWithDistance(test::TestContext& t) {
  const LightingSystem lighting = lightAt(400.0f, 300.0f, 1.0f);
  float previous = lighting.getLightIntensity(Vector2{400.0f, 300.0f});

  for (int distance = 1; distance <= 200; ++distance) {
    const float intensity = lighting.getLightIntensity(
        Vector2{400.0f + static_cast<float>(distance), 300.0f});

    if (static_cast<float>(distance) < LIGHT_RADIUS) {
      FL_CHECK(t, intensity < previous);
      FL_CHECK(t, intensity > 0.0f);
    } else {
      FL_CHECK_EQ(t, intensity, 0.0f);
    }

    previous = intensity;
  }
}

void intensityAtAndBeyondRadius(test::TestContext& t) {
  const LightingSystem lighting = lightAt(0.0f, 0.0f, 1.0f);

  FL_CHECK(t, lighting.getLightIntensity(Vector2{159.9f, 0.0f}) > 0.0f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{160.0f, 0.0f}), 0.0f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{0.0f, -160.0f}), 0.0f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{160.5f, 0.0f}), 0.0f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{120.0f, 120.0f}), 0.0f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{1e4f, -1e4f}), 0.0f);
}

void intensityMatchesLightModel(test::TestContext& t) {
  const float sources[] = {1.0f, 0.9f, 0.35f};
  const float distances[] = {0.0f, 12.0f, 34.2f, 80.0f, 120.0f, 159.0f};
  const float directions[][2] = {{1.0f, 0.0f}, {0.0f, -1.0f}, {0.6f, 0.8f}};

  for (float source : sources) {
    const LightingSystem lighting = lightAt(432.0f, 180.0f, source);

    for (float distance : distances) {
      for (const auto& direction : directions) {
        const Vector2 position{432.0f + direction[0] * distance,
                               180.0f + direction[1] * distance};
        FL_CHECK_NEAR(t, lighting.getLightIntensity(position),
                      expectedIntensity(source, distance), TOLERANCE);
      }
    }
  }
}

void intensityIsIndependentOfDirection(test::TestContext& t) {
  const LightingSystem lighting = lightAt(200.0f, 200.0f, 0.8f);
  const float reference =
      lighting.getLightIntensity(Vector2{200.0f + 100.0f, 200.0f});

  for (int step = 0; step < 16; ++step) {
    const double angle = step * 2.0 * 3.14159265358979 / 16.0;
    const Vector2 position{static_cast<float>(200.0 + 100.0 * std::cos(angle)),
                           static_cast<float>(200.0 + 100.0 * std::sin(angle))};
    FL_CHECK_NEAR(t, lighting.getLightIntensity(position), reference, 1e-5);
  }
}

void nonPositiveSourceIntensityGivesDarkness(test::TestContext& t) {
  const float sources[] = {0.0f, -0.5f, -std::numeric_limits<float>::infinity(),
                           std::numeric_limits<float>::quiet_NaN()};

  for (float source : sources) {
    const LightingSystem lighting = lightAt(100.0f, 100.0f, source);

    FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{100.0f, 100.0f}), 0.0f);
    FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{110.0f, 100.0f}), 0.0f);
    FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{400.0f, 100.0f}), 0.0f);
  }
}

void sourceIntensityIsLimitedToOne(test::TestContext& t) {
  const float sources[] = {1.5f, 100.0f,
                           std::numeric_limits<float>::infinity()};

  for (float source : sources) {
    const LightingSystem lighting = lightAt(100.0f, 100.0f, source);

    FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{100.0f, 100.0f}), 1.0f);
    FL_CHECK_NEAR(t, lighting.getLightIntensity(Vector2{180.0f, 100.0f}),
                  expectedIntensity(1.0, 80.0), TOLERANCE);
  }
}

void updateReplacesPositionAndIntensity(test::TestContext& t) {
  LightingSystem lighting;
  lighting.update(100.0f, 100.0f, 1.0f);
  lighting.update(500.0f, 400.0f, 0.3f);

  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{500.0f, 400.0f}), 0.3f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{100.0f, 100.0f}), 0.0f);

  // Lowering the intensity to zero darkens the previously lit position.
  lighting.update(500.0f, 400.0f, 0.0f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{500.0f, 400.0f}), 0.0f);

  // Restoring it brings the light back.
  lighting.update(500.0f, 400.0f, 1.0f);
  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{500.0f, 400.0f}), 1.0f);
}

void extremePositionsStayFinite(test::TestContext& t) {
  const LightingSystem lighting = lightAt(-1000.0f, 5000.0f, 1.0f);

  FL_CHECK_EQ(t, lighting.getLightIntensity(Vector2{-1000.0f, 5000.0f}), 1.0f);
  FL_CHECK_NEAR(t, lighting.getLightIntensity(Vector2{-1000.0f, 5080.0f}),
                expectedIntensity(1.0, 80.0), TOLERANCE);

  const Vector2 far[] = {{1e6f, 1e6f}, {-1e30f, 0.0f}, {0.0f, 3e38f}};

  for (const Vector2& position : far) {
    const float intensity = lighting.getLightIntensity(position);
    FL_CHECK(t, std::isfinite(intensity));
    FL_CHECK_EQ(t, intensity, 0.0f);
  }
}

} // namespace

int main(int argc, char** argv) {
  return test::runTests(
      "LightingSystem",
      {{"intensityAtSource", intensityAtSource},
       {"intensityDecreasesWithDistance", intensityDecreasesWithDistance},
       {"intensityAtAndBeyondRadius", intensityAtAndBeyondRadius},
       {"intensityMatchesLightModel", intensityMatchesLightModel},
       {"intensityIsIndependentOfDirection", intensityIsIndependentOfDirection},
       {"nonPositiveSourceIntensityGivesDarkness",
        nonPositiveSourceIntensityGivesDarkness},
       {"sourceIntensityIsLimitedToOne", sourceIntensityIsLimitedToOne},
       {"updateReplacesPositionAndIntensity",
        updateReplacesPositionAndIntensity},
       {"extremePositionsStayFinite", extremePositionsStayFinite}},
      argc, argv);
}
