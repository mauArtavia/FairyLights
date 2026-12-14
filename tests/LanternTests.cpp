#include "TestSupport.h"
#include "game/Lantern.h"

#include <cfloat>
#include <cmath>
#include <limits>
#include <vector>

/*
 * Lantern tests: initial state, drain, recharge, energy states and the
 * energy-to-intensity curve (design document, Sections 2 to 6, 9, 12.3 and
 * 14.1).
 *
 * The lantern only changes through its public API, so a given energy is
 * reached by draining it completely and recharging a fraction of the
 * missing energy: from zero, recharge(f) stores exactly 100 * f when that
 * is an exact tenth.
 */

namespace {

constexpr float INF = std::numeric_limits<float>::infinity();
constexpr float NOT_A_NUMBER = std::numeric_limits<float>::quiet_NaN();

/**
 * @brief Drain time that empties a full lantern with a wide margin.
 */
constexpr float FULL_DRAIN_TIME = 1000.0f;

/**
 * @brief Tolerance for drained energies.
 *
 * The lantern keeps its energy in double precision, so drained energies
 * follow the drain formula closely; the tolerance only covers float frame
 * times that are not exact, such as 1/30 s, and the float public API.
 */
constexpr double DRAIN_TOLERANCE = 1e-3;

Lantern depletedLantern() {
  Lantern lantern;
  lantern.update(FULL_DRAIN_TIME);
  return lantern;
}

/**
 * @brief Returns a lantern holding 100 * fraction units of energy.
 */
Lantern lanternWith(float fraction) {
  Lantern lantern = depletedLantern();
  lantern.recharge(fraction);
  return lantern;
}

// --- Initial state and limits ------------------------------------------

void initialState(test::TestContext& t) {
  const Lantern lantern;

  FL_CHECK_EQ(t, lantern.getCurrentEnergy(), Lantern::DEFAULT_INITIAL_ENERGY);
  FL_CHECK_EQ(t, lantern.getMaxEnergy(), Lantern::DEFAULT_MAX_ENERGY);
  FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 100.0f);
  FL_CHECK_EQ(t, lantern.getMaxEnergy(), 100.0f);
  FL_CHECK_EQ(t, lantern.getEnergyPercentage(), 1.0f);
  FL_CHECK(t, !lantern.isDepleted());
  FL_CHECK(t, !lantern.isLowEnergy());
  FL_CHECK_EQ(t, lantern.getIntensity(), 1.0f);
}

void resetRestoresInitialEnergy(test::TestContext& t) {
  Lantern drained;
  drained.update(123.4f);
  drained.reset();
  FL_CHECK_EQ(t, drained.getCurrentEnergy(), 100.0f);

  Lantern depleted = depletedLantern();
  depleted.reset();
  FL_CHECK_EQ(t, depleted.getCurrentEnergy(), 100.0f);
  FL_CHECK(t, !depleted.isDepleted());

  Lantern recharged = lanternWith(0.5f);
  recharged.reset();
  FL_CHECK_EQ(t, recharged.getCurrentEnergy(), 100.0f);
}

void energyStaysWithinLimits(test::TestContext& t) {
  Lantern lantern;
  const float steps[] = {0.5f, 30.0f, 200.0f, 0.0f, 400.0f, 1e6f};
  const float fractions[] = {1.0f, 0.25f, 0.999f, 0.1f, 1.0f, 0.75f};

  for (int i = 0; i < 6; ++i) {
    lantern.update(steps[i]);
    FL_CHECK(t, lantern.getCurrentEnergy() >= 0.0f);
    FL_CHECK(t, lantern.getCurrentEnergy() <= lantern.getMaxEnergy());

    lantern.recharge(fractions[i]);
    FL_CHECK(t, lantern.getCurrentEnergy() >= 0.0f);
    FL_CHECK(t, lantern.getCurrentEnergy() <= lantern.getMaxEnergy());
  }
}

// --- Drain ---------------------------------------------------------------

void drainIsProportionalToDeltaTime(test::TestContext& t) {
  Lantern lantern;

  lantern.update(1.0f);
  FL_CHECK_NEAR(t, lantern.getCurrentEnergy(), 100.0 - Lantern::DRAIN_RATE,
                DRAIN_TOLERANCE);

  lantern.update(10.0f);
  FL_CHECK_NEAR(t, lantern.getCurrentEnergy(),
                100.0 - 11.0 * Lantern::DRAIN_RATE, DRAIN_TOLERANCE);

  lantern.update(0.25f);
  FL_CHECK_NEAR(t, lantern.getCurrentEnergy(),
                100.0 - 11.25 * Lantern::DRAIN_RATE, DRAIN_TOLERANCE);

  FL_CHECK_EQ(t, Lantern::DRAIN_RATE, 0.20f);
}

void drainIsContinuous(test::TestContext& t) {
  Lantern lantern;
  float previous = lantern.getCurrentEnergy();

  for (int frame = 0; frame < 600; ++frame) {
    lantern.update(1.0f / 60.0f);
    FL_CHECK(t, lantern.getCurrentEnergy() < previous);
    previous = lantern.getCurrentEnergy();
  }

  FL_CHECK_NEAR(t, lantern.getCurrentEnergy(), 98.0, DRAIN_TOLERANCE);
}

void drainIsFrameRateIndependent(test::TestContext& t) {
  constexpr double TOTAL_TIME = 50.0;
  const double expected = 100.0 - Lantern::DRAIN_RATE * TOTAL_TIME;

  Lantern single;
  single.update(static_cast<float>(TOTAL_TIME));

  Lantern at30Fps;
  for (int frame = 0; frame < 30 * 50; ++frame) at30Fps.update(1.0f / 30.0f);

  Lantern at144Fps;
  for (int frame = 0; frame < 144 * 50; ++frame) {
    at144Fps.update(1.0f / 144.0f);
  }

  Lantern irregular;
  const float pattern[] = {0.004f, 0.016f, 0.033f, 0.1f, 0.047f};
  for (int cycle = 0; cycle < 250; ++cycle) {
    for (float deltaTime : pattern) irregular.update(deltaTime);
  }

  FL_CHECK_NEAR(t, single.getCurrentEnergy(), expected, DRAIN_TOLERANCE);
  FL_CHECK_NEAR(t, at30Fps.getCurrentEnergy(), expected, DRAIN_TOLERANCE);
  FL_CHECK_NEAR(t, at144Fps.getCurrentEnergy(), expected, DRAIN_TOLERANCE);
  FL_CHECK_NEAR(t, irregular.getCurrentEnergy(), expected, DRAIN_TOLERANCE);
}

void fullDrainIsFrameRateIndependent(test::TestContext& t) {
  const int frameRates[] = {30, 144, 240, 1000};

  for (int frameRate : frameRates) {
    Lantern lantern;
    const float deltaTime = 1.0f / static_cast<float>(frameRate);
    long frames = 0;
    bool negative = false;

    while (!lantern.isDepleted() && frames < 1000L * frameRate) {
      lantern.update(deltaTime);
      ++frames;
      negative = negative || lantern.getCurrentEnergy() < 0.0f;

      if (frames == 50L * frameRate) {
        FL_CHECK_NEAR(t, lantern.getCurrentEnergy(), 90.0, DRAIN_TOLERANCE);
      }
    }

    // Depleted within one frame of the ideal 500 seconds.
    const double seconds = static_cast<double>(frames) / frameRate;
    FL_CHECK_NEAR(t, seconds, 500.0, 1.0 / frameRate + 1e-9);
    FL_CHECK(t, !negative);
    FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 0.0f);
  }
}

void fullLanternLastsAbout500Seconds(test::TestContext& t) {
  Lantern almost;
  almost.update(499.0f);
  FL_CHECK(t, !almost.isDepleted());
  FL_CHECK_NEAR(t, almost.getCurrentEnergy(), 0.2, DRAIN_TOLERANCE);

  Lantern empty;
  empty.update(501.0f);
  FL_CHECK(t, empty.isDepleted());
}

void drainStopsAtZero(test::TestContext& t) {
  Lantern lantern;
  lantern.update(499.0f);
  lantern.update(10.0f);

  FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 0.0f);
  FL_CHECK(t, lantern.isDepleted());

  for (int frame = 0; frame < 100; ++frame) lantern.update(1.0f);

  FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 0.0f);
  FL_CHECK(t, !std::signbit(lantern.getCurrentEnergy()));
  FL_CHECK_EQ(t, lantern.getEnergyPercentage(), 0.0f);
  FL_CHECK_EQ(t, lantern.getIntensity(), 0.0f);
}

void invalidDeltaTimesAreIgnored(test::TestContext& t) {
  const float invalid[] = {0.0f, -0.0f, -1.0f, -1e6f, -INF, NOT_A_NUMBER};

  for (float deltaTime : invalid) {
    Lantern lantern;
    lantern.update(deltaTime);
    FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 100.0f);
  }

  Lantern partial = lanternWith(0.5f);
  partial.update(-5.0f);
  partial.update(NOT_A_NUMBER);
  FL_CHECK_EQ(t, partial.getCurrentEnergy(), 50.0f);
}

void extremeDeltaTimesClampAtZero(test::TestContext& t) {
  const float huge[] = {INF, FLT_MAX, 1e30f};

  for (float deltaTime : huge) {
    Lantern lantern;
    lantern.update(deltaTime);
    FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 0.0f);
    FL_CHECK(t, !std::isnan(lantern.getCurrentEnergy()));
    FL_CHECK(t, lantern.isDepleted());
  }

  // A delta time far below the energy's precision changes nothing.
  Lantern tiny;
  tiny.update(std::numeric_limits<float>::denorm_min());
  FL_CHECK_EQ(t, tiny.getCurrentEnergy(), 100.0f);
}

// --- Recharge ------------------------------------------------------------

void rechargeRecoversFractionOfMissingEnergy(test::TestContext& t) {
  /*
   * Section 6.3 examples, extended to the five crystal fractions:
   * E + p * (100 - E).
   */
  struct Row {
      float start;
      float expected[5];
  };

  const float fractions[5] = {0.10f, 0.25f, 0.50f, 0.75f, 1.0f};
  const Row rows[] = {{0.80f, {82.0f, 85.0f, 90.0f, 95.0f, 100.0f}},
                      {0.50f, {55.0f, 62.5f, 75.0f, 87.5f, 100.0f}},
                      {0.20f, {28.0f, 40.0f, 60.0f, 80.0f, 100.0f}},
                      {0.00f, {10.0f, 25.0f, 50.0f, 75.0f, 100.0f}}};

  for (const Row& row : rows) {
    for (int i = 0; i < 5; ++i) {
      Lantern lantern = lanternWith(row.start);
      FL_CHECK_EQ(t, lantern.getCurrentEnergy(), row.start * 100.0f);

      lantern.recharge(fractions[i]);
      FL_CHECK_EQ(t, lantern.getCurrentEnergy(), row.expected[i]);
    }
  }
}

void rechargeWithFullLanternChangesNothing(test::TestContext& t) {
  const float fractions[] = {0.1f, 0.5f, 1.0f};

  for (float fraction : fractions) {
    Lantern lantern;
    lantern.recharge(fraction);
    FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 100.0f);
  }
}

void rechargeNeverExceedsMaximum(test::TestContext& t) {
  Lantern almostFull = lanternWith(0.999f);
  FL_CHECK_EQ(t, almostFull.getCurrentEnergy(), 99.9f);

  // 99.9 is still below the maximum, so it can be recharged (Section 6.4).
  almostFull.recharge(0.25f);
  FL_CHECK_EQ(t, almostFull.getCurrentEnergy(), 100.0f);

  Lantern half = lanternWith(0.5f);
  half.recharge(1.0f);
  FL_CHECK_EQ(t, half.getCurrentEnergy(), 100.0f);

  Lantern drained;
  drained.update(0.3f);
  drained.recharge(1.0f);
  FL_CHECK_EQ(t, drained.getCurrentEnergy(), 100.0f);
  drained.update(0.001f);
  drained.recharge(0.1f);
  FL_CHECK(t, drained.getCurrentEnergy() <= drained.getMaxEnergy());
}

void invalidRechargeFractionsAreIgnored(test::TestContext& t) {
  const float invalid[] = {-0.1f, -1.0f, 1.0001f,     2.0f,
                           INF,   -INF,  NOT_A_NUMBER};

  for (float fraction : invalid) {
    Lantern lantern = lanternWith(0.5f);
    lantern.recharge(fraction);
    FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 50.0f);
  }
}

void zeroRechargeIsNotRounded(test::TestContext& t) {
  // 99.9754 is not an exact tenth; a zero recharge must keep it as is.
  Lantern lantern;
  lantern.update(0.123f);
  const float before = lantern.getCurrentEnergy();

  lantern.recharge(0.0f);
  FL_CHECK_EQ(t, lantern.getCurrentEnergy(), before);

  Lantern depleted = depletedLantern();
  depleted.recharge(0.0f);
  FL_CHECK_EQ(t, depleted.getCurrentEnergy(), 0.0f);
}

void rechargeRoundsUpToTenths(test::TestContext& t) {
  /*
   * Section 12.3: results are rounded up to the next tenth unless they
   * already are an exact tenth. From zero the formula result is 100 * f.
   */
  struct Case {
      float fraction;
      float expected;
  };

  const Case cases[] = {{0.99f, 99.0f},   {0.9901f, 99.1f},  {0.991f, 99.1f},
                        {0.9911f, 99.2f}, {0.9991f, 100.0f}, {0.123f, 12.3f},
                        {0.5f, 50.0f},    {0.0001f, 0.1f}};

  for (const Case& c : cases) {
    Lantern lantern = lanternWith(c.fraction);
    FL_CHECK_EQ(t, lantern.getCurrentEnergy(), c.expected);
  }

  // A drained, non-tenth energy: 49.99 + 0.1 * 50.01 = 54.991 -> 55.0.
  Lantern drained = lanternWith(0.5f);
  drained.update(0.05f);
  drained.recharge(0.1f);
  FL_CHECK_EQ(t, drained.getCurrentEnergy(), 55.0f);
}

void rechargeAfterDrainFollowsDecimalResult(test::TestContext& t) {
  /*
   * Draining 343 s leaves 31.4 units, and a 50% recharge gives exactly
   * 31.4 + 0.5 * 68.6 = 65.7, an exact tenth that must not be rounded up.
   * Rounding errors in the drained energy must not add an extra tenth.
   */
  Lantern lantern;
  lantern.update(343.0f);
  lantern.recharge(0.5f);
  FL_CHECK_EQ(t, lantern.getCurrentEnergy(), 65.7f);

  // 348 s leaves 30.4: 30.4 + 0.25 * 69.6 = 47.8.
  Lantern other;
  other.update(348.0f);
  other.recharge(0.25f);
  FL_CHECK_EQ(t, other.getCurrentEnergy(), 47.8f);
}

// --- Energy states -------------------------------------------------------

void lowEnergyThreshold(test::TestContext& t) {
  FL_CHECK_EQ(t, Lantern::LOW_ENERGY_THRESHOLD, 0.20f);

  FL_CHECK(t, lanternWith(0.20f).isLowEnergy());
  FL_CHECK(t, lanternWith(0.199f).isLowEnergy());
  FL_CHECK(t, !lanternWith(0.201f).isLowEnergy());
  FL_CHECK(t, lanternWith(0.001f).isLowEnergy());
  FL_CHECK(t, !Lantern().isLowEnergy());

  // Just above and just below 20 through drain.
  Lantern above;
  above.update(399.99f);
  FL_CHECK(t, above.getCurrentEnergy() > 20.0f);
  FL_CHECK(t, !above.isLowEnergy());

  Lantern below = lanternWith(0.20f);
  below.update(0.001f);
  FL_CHECK(t, below.getCurrentEnergy() < 20.0f);
  FL_CHECK(t, below.isLowEnergy());

  // Low energy and depleted are mutually exclusive.
  FL_CHECK(t, !depletedLantern().isLowEnergy());
}

void lowEnergyIsNotReportedEarly(test::TestContext& t) {
  /*
   * The energy approaches 20 units in steps of about 2e-7 units, much
   * finer than a float can tell apart near 20. The expected energy follows
   * the drain formula, 100 - DRAIN_RATE * elapsed time, so the first update
   * reported as low must be the one that really reaches 20, not one that
   * is still slightly above it.
   */
  Lantern lantern;
  constexpr float APPROACH_TIME = 399.99f;
  constexpr float STEP = 1e-6f;

  lantern.update(APPROACH_TIME);
  double elapsed = APPROACH_TIME;

  FL_CHECK(t, !lantern.isLowEnergy());

  bool reachedLow = false;
  for (int step = 0; step < 20000 && !reachedLow; ++step) {
    lantern.update(STEP);
    elapsed += STEP;

    if (lantern.isLowEnergy()) {
      const double expected =
          100.0 - static_cast<double>(Lantern::DRAIN_RATE) * elapsed;
      FL_CHECK(t, expected <= 20.0 + 1e-9);
      FL_CHECK(t, expected > 20.0 - 1e-6);
      reachedLow = true;
    }
  }

  FL_CHECK(t, reachedLow);
}

void depletedState(test::TestContext& t) {
  FL_CHECK(t, depletedLantern().isDepleted());
  FL_CHECK(t, !Lantern().isDepleted());
  FL_CHECK(t, !lanternWith(0.001f).isDepleted());

  // A tiny positive energy is not depleted.
  Lantern almost = lanternWith(0.001f);
  almost.update(0.4999f);
  FL_CHECK(t, almost.getCurrentEnergy() > 0.0f);
  FL_CHECK(t, !almost.isDepleted());
  FL_CHECK(t, almost.isLowEnergy());

  // Recharging a depleted lantern leaves the depleted state.
  Lantern recovered = depletedLantern();
  recovered.recharge(0.1f);
  FL_CHECK(t, !recovered.isDepleted());
}

void energyPercentage(test::TestContext& t) {
  FL_CHECK_EQ(t, Lantern().getEnergyPercentage(), 1.0f);
  FL_CHECK_EQ(t, lanternWith(0.5f).getEnergyPercentage(), 0.5f);
  FL_CHECK_NEAR(t, lanternWith(0.123f).getEnergyPercentage(), 0.123, 1e-6);
  FL_CHECK_EQ(t, depletedLantern().getEnergyPercentage(), 0.0f);
}

// --- Intensity curve -----------------------------------------------------

void intensityAtControlPoints(test::TestContext& t) {
  // Sections 4.1 and 9.1.
  struct Point {
      float energy;
      float intensity;
  };

  const Point points[] = {{0.00f, 0.00f}, {0.05f, 0.20f}, {0.10f, 0.35f},
                          {0.25f, 0.65f}, {0.50f, 0.90f}, {0.75f, 0.97f}};

  for (const Point& point : points) {
    FL_CHECK_EQ(t, lanternWith(point.energy).getIntensity(), point.intensity);
  }

  FL_CHECK_EQ(t, Lantern().getIntensity(), 1.0f);
}

void intensityMatchesDocumentedValues(test::TestContext& t) {
  // Section 14.1, rounded to four decimals.
  struct Point {
      float energy;
      double intensity;
  };

  const Point points[] = {{0.90f, 0.9920}, {0.60f, 0.9364}, {0.35f, 0.7769},
                          {0.20f, 0.5693}, {0.15f, 0.4677}, {0.075f, 0.2809},
                          {0.01f, 0.0441}};

  for (const Point& point : points) {
    FL_CHECK_NEAR(t, lanternWith(point.energy).getIntensity(), point.intensity,
                  5e-5);
  }
}

void intensityIsMonotoneAndBounded(test::TestContext& t) {
  Lantern lantern;
  float previous = lantern.getIntensity();
  int samples = 0;

  // Steps of 0.01 energy units, from full to depleted.
  while (!lantern.isDepleted()) {
    lantern.update(0.05f);
    const float intensity = lantern.getIntensity();

    if (intensity > previous || intensity < 0.0f || intensity > 1.0f) {
      FL_CHECK(t, intensity <= previous);
      FL_CHECK(t, intensity >= 0.0f && intensity <= 1.0f);
      break;
    }

    previous = intensity;
    ++samples;
  }

  FL_CHECK(t, samples > 9000);
  FL_CHECK_EQ(t, lantern.getIntensity(), 0.0f);

  // Positive energy always gives positive light.
  FL_CHECK(t, lanternWith(0.001f).getIntensity() > 0.0f);
}

} // namespace

int main(int argc, char** argv) {
  return test::runTests(
      "Lantern",
      {{"initialState", initialState},
       {"resetRestoresInitialEnergy", resetRestoresInitialEnergy},
       {"energyStaysWithinLimits", energyStaysWithinLimits},
       {"drainIsProportionalToDeltaTime", drainIsProportionalToDeltaTime},
       {"drainIsContinuous", drainIsContinuous},
       {"drainIsFrameRateIndependent", drainIsFrameRateIndependent},
       {"fullDrainIsFrameRateIndependent", fullDrainIsFrameRateIndependent},
       {"fullLanternLastsAbout500Seconds", fullLanternLastsAbout500Seconds},
       {"drainStopsAtZero", drainStopsAtZero},
       {"invalidDeltaTimesAreIgnored", invalidDeltaTimesAreIgnored},
       {"extremeDeltaTimesClampAtZero", extremeDeltaTimesClampAtZero},
       {"rechargeRecoversFractionOfMissingEnergy",
        rechargeRecoversFractionOfMissingEnergy},
       {"rechargeWithFullLanternChangesNothing",
        rechargeWithFullLanternChangesNothing},
       {"rechargeNeverExceedsMaximum", rechargeNeverExceedsMaximum},
       {"invalidRechargeFractionsAreIgnored",
        invalidRechargeFractionsAreIgnored},
       {"zeroRechargeIsNotRounded", zeroRechargeIsNotRounded},
       {"rechargeRoundsUpToTenths", rechargeRoundsUpToTenths},
       {"rechargeAfterDrainFollowsDecimalResult",
        rechargeAfterDrainFollowsDecimalResult},
       {"lowEnergyThreshold", lowEnergyThreshold},
       {"lowEnergyIsNotReportedEarly", lowEnergyIsNotReportedEarly},
       {"depletedState", depletedState},
       {"energyPercentage", energyPercentage},
       {"intensityAtControlPoints", intensityAtControlPoints},
       {"intensityMatchesDocumentedValues", intensityMatchesDocumentedValues},
       {"intensityIsMonotoneAndBounded", intensityIsMonotoneAndBounded}},
      argc, argv);
}
