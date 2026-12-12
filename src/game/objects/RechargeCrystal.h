#ifndef FAIRY_LIGHTS_RECHARGE_CRYSTAL_H
#define FAIRY_LIGHTS_RECHARGE_CRYSTAL_H

#include "../Vector2.h"
#include "InteractiveObject.h"

/**
 * @enum CrystalType
 * @brief Recharge crystal colors, each with its own energy recovery.
 */
enum class CrystalType { Green, Blue, Yellow, Red, Purple };

/**
 * @class RechargeCrystal
 * @brief Single-use object that recovers part of the lantern's energy.
 *
 * A crystal can be collected once, by interacting with it, while the
 * lantern is missing energy. It needs no light to be used. It does not
 * know about the lantern: an external coordinator (currently Game)
 * reports whether a recharge is needed through setRechargeNeeded(), and
 * applies the recovery after consumeCollection() reports a collection.
 */
class RechargeCrystal : public InteractiveObject {
  public:
    /**
     * @brief Constructs an available crystal at the given world position.
     *
     * @param position Crystal position in world coordinates.
     * @param type Crystal type, which sets its energy recovery.
     */
    RechargeCrystal(const Vector2& position, CrystalType type);

    /**
     * @brief Returns the crystal position in world coordinates.
     */
    Vector2 getPosition() const override;

    /**
     * @brief Indicates whether the crystal can be collected.
     *
     * @return true while the crystal is available and a recharge is
     * needed, false otherwise.
     */
    bool canInteract() const override;

    /**
     * @brief Collects the crystal.
     *
     * The crystal stops being available and the collection is reported
     * by consumeCollection(). Does nothing if the crystal cannot be
     * collected.
     */
    void interact() override;

    /**
     * @brief Returns the crystal type.
     */
    CrystalType getType() const;

    /**
     * @brief Fraction of the missing energy the crystal recovers.
     *
     * Green 0.10, Blue 0.25, Yellow 0.50, Red 0.75 and Purple 1.00.
     */
    float getRecoveryFraction() const;

    /**
     * @brief Indicates whether the crystal has not been collected yet.
     */
    bool isAvailable() const;

    /**
     * @brief Sets whether the lantern currently needs a recharge.
     *
     * A crystal is never collected while the lantern is full.
     *
     * @param needed true if the lantern is missing energy.
     */
    void setRechargeNeeded(bool needed);

    /**
     * @brief Reports and clears a pending collection.
     *
     * @return true if the crystal was collected since the last call,
     * false otherwise.
     */
    bool consumeCollection();

    /**
     * @brief Restores the initial state set by the constructor.
     *
     * The crystal becomes available again and any pending collection is
     * discarded. Whether a recharge is needed is reported again by the
     * coordinator before each interaction.
     */
    void reset();

  private:
    /**
     * @brief Crystal position in world coordinates.
     */
    Vector2 position;

    /**
     * @brief Crystal type.
     */
    CrystalType type;

    /**
     * @brief Whether the crystal has not been collected yet.
     */
    bool available;

    /**
     * @brief Whether the lantern currently needs a recharge.
     */
    bool rechargeNeeded;

    /**
     * @brief Whether a collection is waiting to be reported.
     */
    bool collectionPending;
};

#endif // FAIRY_LIGHTS_RECHARGE_CRYSTAL_H
