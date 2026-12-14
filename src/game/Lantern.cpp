#include "Lantern.h"

#include "Log.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <system_error>

namespace {
/**
 * @brief Number of tenths in one energy unit.
 */
constexpr double TENTHS_PER_UNIT = 10.0;

/**
 * @brief Distance, in tenths, below which a value counts as an exact tenth.
 *
 * The fraction and the maximum reach the rounding already converted to
 * their exact decimal value (see toShortestDecimal), and the current
 * energy is kept in double precision, so the only error left is the
 * double arithmetic itself: about 1e-13 tenths for energies up to 100.
 * Any excess above 1e-9 tenths (1e-10 units) counts as real and is
 * rounded up.
 */
constexpr double EXACT_TENTH_TOLERANCE = 1e-9;

/**
 * @brief Returns the shortest decimal that identifies a float, as double.
 *
 * A float cannot hold most decimals exactly: 99.3f is stored as
 * 99.3000030517578125. Taking the fewest digits that still convert back
 * to the same float recovers the decimal it was meant to be (99.3), so
 * an exact tenth is not mistaken for a tenth plus a small excess.
 *
 * std::to_chars without a format already yields that shortest
 * round-trip form, and std::from_chars reads it back as a double. Both
 * ignore the C locale, so a comma decimal separator cannot break them.
 */
double toShortestDecimal(float value) {
  // If either conversion fails, the original value is returned as a
  // fallback. It stays a valid energy, but it may keep the binary
  // representation error this conversion is meant to remove.
  char buffer[32];
  const std::to_chars_result written =
      std::to_chars(buffer, buffer + sizeof(buffer), value);
  if (written.ec != std::errc()) return value;

  double decimal = 0.0;
  const std::from_chars_result read =
      std::from_chars(buffer, written.ptr, decimal);
  if (read.ec != std::errc() || read.ptr != written.ptr) return value;

  return decimal;
}

/**
 * @brief Rounds up to the next tenth unless the value already is one.
 *
 * 99.1 stays 99.1; 99.100001 and 99.19 become 99.2.
 */
double roundUpToTenth(double value) {
  const double tenths = value * TENTHS_PER_UNIT;
  const double nearestTenth = std::round(tenths);
  if (std::fabs(tenths - nearestTenth) <= EXACT_TENTH_TOLERANCE) {
    return nearestTenth / TENTHS_PER_UNIT;
  }
  return std::ceil(tenths) / TENTHS_PER_UNIT;
}

/**
 * @brief Number of control points of the energy-to-intensity curve.
 */
constexpr std::size_t CURVE_POINTS = 7;

/**
 * @brief Normalized energy of each control point, strictly increasing.
 */
constexpr std::array<float, CURVE_POINTS> CURVE_ENERGY = {
    0.0f, 0.05f, 0.10f, 0.25f, 0.50f, 0.75f, 1.0f};

/**
 * @brief Light intensity of each control point, non-decreasing.
 */
constexpr std::array<float, CURVE_POINTS> CURVE_INTENSITY = {
    0.0f, 0.20f, 0.35f, 0.65f, 0.90f, 0.97f, 1.0f};

/**
 * @brief Tangent at an end point of the curve.
 *
 * Uses the one-sided three-point estimate, then applies the
 * Fritsch-Carlson corrections that keep the end segment monotone: a
 * tangent pointing against the end segment becomes zero, and one that
 * is too steep, next to a change of direction, is limited to three
 * times the segment slope.
 *
 * @param h0 Width of the end segment.
 * @param h1 Width of the segment next to it.
 * @param d0 Slope of the end segment.
 * @param d1 Slope of the segment next to it.
 */
double endTangent(double h0, double h1, double d0, double d1) {
  const double tangent = ((2.0 * h0 + h1) * d0 - h0 * d1) / (h0 + h1);
  if (tangent * d0 <= 0.0) return 0.0;
  if (d0 * d1 < 0.0 && std::fabs(tangent) > 3.0 * std::fabs(d0)) {
    return 3.0 * d0;
  }
  return tangent;
}

/**
 * @brief Computes the PCHIP tangent at every control point.
 *
 * Inner tangents are the weighted harmonic mean of the slopes of the two
 * neighbouring segments (Fritsch-Carlson), or zero when the curve is
 * flat or changes direction there. The harmonic mean never exceeds three
 * times the smaller slope, which keeps every segment monotone and free
 * of overshoot.
 */
std::array<double, CURVE_POINTS> computeCurveTangents() {
  constexpr std::size_t SEGMENTS = CURVE_POINTS - 1;

  std::array<double, SEGMENTS> width{};
  std::array<double, SEGMENTS> slope{};
  for (std::size_t k = 0; k < SEGMENTS; ++k) {
    width[k] = static_cast<double>(CURVE_ENERGY[k + 1]) - CURVE_ENERGY[k];
    slope[k] =
        (static_cast<double>(CURVE_INTENSITY[k + 1]) - CURVE_INTENSITY[k]) /
        width[k];
  }

  std::array<double, CURVE_POINTS> tangent{};
  for (std::size_t k = 1; k < SEGMENTS; ++k) {
    if (slope[k - 1] * slope[k] <= 0.0) {
      tangent[k] = 0.0;
      continue;
    }
    const double w1 = 2.0 * width[k] + width[k - 1];
    const double w2 = width[k] + 2.0 * width[k - 1];
    tangent[k] = (w1 + w2) / (w1 / slope[k - 1] + w2 / slope[k]);
  }

  tangent[0] = endTangent(width[0], width[1], slope[0], slope[1]);
  tangent[SEGMENTS] = endTangent(width[SEGMENTS - 1], width[SEGMENTS - 2],
                                 slope[SEGMENTS - 1], slope[SEGMENTS - 2]);

  return tangent;
}
} // namespace

Lantern::Lantern()
    : maxEnergy(DEFAULT_MAX_ENERGY), initialEnergy(DEFAULT_INITIAL_ENERGY),
      currentEnergy(DEFAULT_INITIAL_ENERGY) {}

void Lantern::update(float deltaTime) {
  // Written as !(x > 0) so that NaN is ignored as well.
  if (!(deltaTime > 0.0f)) return;
  if (isDepleted()) return;

  const double previousEnergy = currentEnergy;
  const bool wasLowEnergy = Log::DEBUG_ENABLED && isLowEnergy();

  // The energy is kept in double precision, so many small frame-sized
  // drains add up to the same result as one large drain of the same time.
  currentEnergy =
      std::max(0.0, currentEnergy - static_cast<double>(DRAIN_RATE) *
                                        static_cast<double>(deltaTime));

  if (Log::DEBUG_ENABLED) {
    // Consumption is logged when it crosses a 5% threshold. Thresholds are
    // checked from the lowest up, so an update that crosses several only
    // reports the lowest one reached. Reaching a threshold counts.
    constexpr int THRESHOLD_STEPS = 20;
    for (int step = 0; step < THRESHOLD_STEPS; ++step) {
      const double threshold =
          static_cast<double>(maxEnergy) * step / THRESHOLD_STEPS;
      if (previousEnergy > threshold && currentEnergy <= threshold) {
        FL_LOG_DEBUG("Lantern", "Energy level "
                                    << step * 5 << "%: " << currentEnergy
                                    << " (" << getEnergyPercentage() * 100.0f
                                    << "%), intensity " << std::setprecision(2)
                                    << getIntensity() << ".");
        break;
      }
    }

    if (!wasLowEnergy && isLowEnergy()) {
      FL_LOG_DEBUG("Lantern", "Low energy: " << currentEnergy << " ("
                                             << getEnergyPercentage() * 100.0f
                                             << "%).");
    }

    if (isDepleted()) { FL_LOG_DEBUG("Lantern", "Depleted."); }
  }
}

void Lantern::recharge(float recoveryFraction) {
  // Written as a negated range check so that NaN is ignored as well.
  if (!(recoveryFraction >= 0.0f && recoveryFraction <= 1.0f)) {
    FL_LOG_DEBUG("Lantern", "Recharge ignored: invalid fraction "
                                << std::setprecision(2) << recoveryFraction
                                << ".");
    return;
  }
  // A zero recovery must not change the energy, even through rounding.
  if (recoveryFraction == 0.0f) {
    FL_LOG_DEBUG("Lantern", "Recharge ignored: zero fraction.");
    return;
  }
  if (currentEnergy >= maxEnergy) {
    FL_LOG_DEBUG("Lantern", "Recharge ignored: lantern full.");
    return;
  }

  const double previousEnergy = currentEnergy;

  // The current energy already is a double, so it needs no conversion.
  const double current = currentEnergy;
  const double fraction = toShortestDecimal(recoveryFraction);
  const double maximum = toShortestDecimal(maxEnergy);
  const double recovered = current + fraction * (maximum - current);

  currentEnergy = std::min(maximum, roundUpToTenth(recovered));

  FL_LOG_DEBUG("Lantern",
               "Recharge " << std::setprecision(0) << recoveryFraction * 100.0f
                           << "%: " << std::setprecision(1) << previousEnergy
                           << " -> " << currentEnergy << ".");
}

void Lantern::reset() {
  FL_LOG_DEBUG("Lantern", "Energy reset: " << currentEnergy << " -> "
                                           << initialEnergy << ".");

  currentEnergy = initialEnergy;
}

float Lantern::getCurrentEnergy() const {
  return static_cast<float>(currentEnergy);
}

float Lantern::getMaxEnergy() const {
  return maxEnergy;
}

float Lantern::getEnergyPercentage() const {
  return static_cast<float>(currentEnergy / maxEnergy);
}

bool Lantern::isDepleted() const {
  return currentEnergy <= 0.0;
}

bool Lantern::isLowEnergy() const {
  /*
   * Compared in double precision against the threshold's decimal value
   * (0.2, not the float 0.2000000030), so energy just above 20% is never
   * reported as low because of rounding to float.
   */
  static const double threshold = toShortestDecimal(LOW_ENERGY_THRESHOLD);

  return !isDepleted() &&
         currentEnergy / static_cast<double>(maxEnergy) <= threshold;
}

float Lantern::getIntensity() const {
  const float energy = getEnergyPercentage();

  // The end points are returned exactly. A NaN energy fails every
  // comparison, so it falls into the first case.
  if (!(energy > 0.0f)) return 0.0f;
  if (energy >= 1.0f) return 1.0f;

  static const std::array<double, CURVE_POINTS> tangent =
      computeCurveTangents();

  // Segment k holds CURVE_ENERGY[k] <= energy < CURVE_ENERGY[k + 1].
  std::size_t k = 0;
  while (k + 2 < CURVE_POINTS && energy >= CURVE_ENERGY[k + 1]) ++k;

  const double x0 = CURVE_ENERGY[k];
  const double width = static_cast<double>(CURVE_ENERGY[k + 1]) - x0;
  const double t = (energy - x0) / width;
  const double t2 = t * t;
  const double t3 = t2 * t;

  // Cubic Hermite basis. At t = 0 only the first term remains, so a
  // control point returns its intensity exactly.
  const double value = (2.0 * t3 - 3.0 * t2 + 1.0) * CURVE_INTENSITY[k] +
                       (t3 - 2.0 * t2 + t) * width * tangent[k] +
                       (-2.0 * t3 + 3.0 * t2) * CURVE_INTENSITY[k + 1] +
                       (t3 - t2) * width * tangent[k + 1];

  return static_cast<float>(std::clamp(value, 0.0, 1.0));
}
