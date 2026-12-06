#ifndef FAIRY_LIGHTS_VECTOR2_H
#define FAIRY_LIGHTS_VECTOR2_H

/**
 * @struct Vector2
 * @brief Represents a two-dimensional position.
 *
 * This structure is currently used for both world and screen
 * coordinates. Keeping the representation simple allows the
 * prototype to evolve without introducing unnecessary abstractions.
 *
 * It lives in its own header so that systems and objects can share
 * the type without depending on Game.h.
 */
struct Vector2 {
    float x;
    float y;
};

#endif // FAIRY_LIGHTS_VECTOR2_H
