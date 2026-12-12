#include "RechargeCrystal.h"

RechargeCrystal::RechargeCrystal(const Vector2& position, CrystalType type)
    : position(position), type(type), available(true), rechargeNeeded(false),
      collectionPending(false) {}

Vector2 RechargeCrystal::getPosition() const {
  return position;
}

bool RechargeCrystal::canInteract() const {
  return available && rechargeNeeded;
}

void RechargeCrystal::interact() {
  if (!canInteract()) { return; }

  available = false;
  collectionPending = true;
}

CrystalType RechargeCrystal::getType() const {
  return type;
}

float RechargeCrystal::getRecoveryFraction() const {
  switch (type) {
  case CrystalType::Green:
    return 0.10f;
  case CrystalType::Blue:
    return 0.25f;
  case CrystalType::Yellow:
    return 0.50f;
  case CrystalType::Red:
    return 0.75f;
  case CrystalType::Purple:
    return 1.0f;
  }

  return 0.0f;
}

bool RechargeCrystal::isAvailable() const {
  return available;
}

void RechargeCrystal::setRechargeNeeded(bool needed) {
  rechargeNeeded = needed;
}

bool RechargeCrystal::consumeCollection() {
  const bool pending = collectionPending;
  collectionPending = false;

  return pending;
}

void RechargeCrystal::reset() {
  available = true;
  collectionPending = false;
}
