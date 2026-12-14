#ifndef FAIRY_LIGHTS_LANTERN_H
#define FAIRY_LIGHTS_LANTERN_H

/**
 * @class Lantern
 * @brief Manages the energy supply of the player's lantern.
 *
 * The lantern holds a limited amount of energy that drains continuously
 * over time and can be partially or fully recovered. It models the
 * energy values and how much light that energy provides, as a normalized
 * intensity; it knows nothing about rendering, the lighting system, input
 * or the game loop.
 *
 * The invariant 0 <= currentEnergy <= maxEnergy always holds.
 */
class Lantern {
  public:
    /**
     * @brief Constructs a lantern charged with the default initial energy.
     */
    Lantern();

    /**
     * @brief Drains energy according to the elapsed time.
     *
     * Applies currentEnergy = max(0, currentEnergy - drainRate * deltaTime).
     * Non-positive delta times are ignored, and a depleted lantern stays
     * at zero.
     *
     * @param deltaTime Elapsed time since the previous update, in seconds.
     */
    void update(float deltaTime);

    /**
     * @brief Recovers a fraction of the missing energy.
     *
     * Applies currentEnergy += recoveryFraction * (maxEnergy -
     * currentEnergy). Fractions outside [0, 1] are ignored, and nothing
     * happens when the lantern is already full. A fraction of zero leaves
     * the energy unchanged; it is never rounded up.
     *
     * The result is rounded up to the next tenth of a unit unless it
     * already is an exact tenth (99.1 stays 99.1, 99.11 becomes 99.2),
     * and never exceeds the maximum energy.
     *
     * @param recoveryFraction Fraction of the missing energy to recover.
     */
    void recharge(float recoveryFraction);

    /**
     * @brief Restores the current energy to its initial value.
     */
    void reset();

    /**
     * @brief Returns the current energy, in units.
     */
    float getCurrentEnergy() const;

    /**
     * @brief Returns the maximum energy capacity, in units.
     */
    float getMaxEnergy() const;

    /**
     * @brief Returns the current energy as a fraction of the maximum.
     *
     * @return Normalized energy in [0, 1].
     */
    float getEnergyPercentage() const;

    /**
     * @brief Indicates whether the lantern has no energy left.
     */
    bool isDepleted() const;

    /**
     * @brief Indicates whether the energy is low but not depleted.
     *
     * @return true when 0 < energy <= LOW_ENERGY_THRESHOLD of the maximum.
     */
    bool isLowEnergy() const;

    /**
     * @brief Returns the light intensity the current energy provides.
     *
     * Maps getEnergyPercentage() through the energy-to-intensity curve,
     * interpolated with a monotone piecewise cubic Hermite (PCHIP,
     * Fritsch-Carlson) through these control points:
     *
     * | Energy | 0.00 | 0.05 | 0.10 | 0.25 | 0.50 | 0.75 | 1.00 |
     * | ------ | ---- | ---- | ---- | ---- | ---- | ---- | ---- |
     * | Light  | 0.00 | 0.20 | 0.35 | 0.65 | 0.90 | 0.97 | 1.00 |
     *
     * The curve passes through every control point, never decreases and
     * never overshoots them. A depleted lantern returns exactly 0, a full
     * one exactly 1, and an undefined (NaN) energy returns 0.
     *
     * @return Normalized intensity multiplier in [0, 1].
     */
    float getIntensity() const;

    /**
     * @brief Default maximum energy capacity, in units.
     */
    static constexpr float DEFAULT_MAX_ENERGY = 100.0f;

    /**
     * @brief Default energy the lantern starts with, in units.
     */
    static constexpr float DEFAULT_INITIAL_ENERGY = 100.0f;

    /**
     * @brief Energy consumed per second, in units.
     */
    static constexpr float DRAIN_RATE = 0.20f;

    /**
     * @brief Fraction of the maximum energy considered low.
     */
    static constexpr float LOW_ENERGY_THRESHOLD = 0.20f;

  private:
    /**
     * @brief Maximum energy capacity, in units.
     */
    float maxEnergy;

    /**
     * @brief Energy restored by reset(), in units.
     */
    float initialEnergy;

    /**
     * @brief Energy currently available, in units.
     *
     * Stored in double precision so that continuous drain does not
     * accumulate float rounding errors, which would make it depend on the
     * frame rate. The public API still exposes it as float.
     */
    double currentEnergy;
};

#endif // FAIRY_LIGHTS_LANTERN_H
