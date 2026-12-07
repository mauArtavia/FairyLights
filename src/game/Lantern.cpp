#include "Lantern.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <system_error>

namespace {
/**
 * @brief Number of tenths in one energy unit.
 */
constexpr double TENTHS_PER_UNIT = 10.0;

/**
 * @brief Distance, in tenths, below which a value counts as an exact tenth.
 *
 * Inputs reach the rounding already converted to their exact decimal
 * value (see toShortestDecimal), so the only error left is the double
 * arithmetic itself: about 1e-13 tenths for energies up to 100. The
 * smallest real excess a float energy near 100 can hold is one float
 * step, about 7.6e-5 tenths. 1e-9 sits safely between both.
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
} // namespace

Lantern::Lantern()
    : maxEnergy(DEFAULT_MAX_ENERGY), initialEnergy(DEFAULT_INITIAL_ENERGY),
      currentEnergy(DEFAULT_INITIAL_ENERGY) {}

void Lantern::update(float deltaTime) {
  // Written as !(x > 0) so that NaN is ignored as well.
  if (!(deltaTime > 0.0f)) return;
  if (isDepleted()) return;

  currentEnergy = std::max(0.0f, currentEnergy - DRAIN_RATE * deltaTime);
}

void Lantern::recharge(float recoveryFraction) {
  // Written as a negated range check so that NaN is ignored as well.
  if (!(recoveryFraction >= 0.0f && recoveryFraction <= 1.0f)) return;
  // A zero recovery must not change the energy, even through rounding.
  if (recoveryFraction == 0.0f) return;
  if (currentEnergy >= maxEnergy) return;

  const double current = toShortestDecimal(currentEnergy);
  const double fraction = toShortestDecimal(recoveryFraction);
  const double maximum = toShortestDecimal(maxEnergy);
  const double recovered = current + fraction * (maximum - current);

  currentEnergy =
      static_cast<float>(std::min(maximum, roundUpToTenth(recovered)));
}

void Lantern::reset() {
  currentEnergy = initialEnergy;
}

float Lantern::getCurrentEnergy() const {
  return currentEnergy;
}

float Lantern::getMaxEnergy() const {
  return maxEnergy;
}

float Lantern::getEnergyPercentage() const {
  return currentEnergy / maxEnergy;
}

bool Lantern::isDepleted() const {
  return currentEnergy <= 0.0f;
}

bool Lantern::isLowEnergy() const {
  return !isDepleted() && getEnergyPercentage() <= LOW_ENERGY_THRESHOLD;
}
