#ifndef FAIRY_LIGHTS_LIGHTING_SYSTEM_H
#define FAIRY_LIGHTS_LIGHTING_SYSTEM_H

#include "../Vector2.h"

#include <SDL2/SDL.h>
#include <cstddef>
#include <vector>

/**
 * @class LightingSystem
 * @brief Manages the game's dynamic lighting and darkness overlay.
 *
 * The system generates a radial light mask centered on a screen
 * position. Pixels farther from the light source become darker.
 */
class LightingSystem {
  public:
    /**
     * @brief Initializes the lighting system.
     *
     * @param renderer SDL renderer used to draw the lighting overlay.
     * @param width Width of the rendering area in pixels.
     * @param height Height of the rendering area in pixels.
     *
     * @return true if initialization succeeds, false otherwise.
     */
    bool initialize(SDL_Renderer* renderer, int width, int height);

    /**
     * @brief Releases resources owned by the lighting system.
     */
    void shutdown();

    /**
     * @brief Updates the light source position in screen coordinates.
     *
     * @param x Horizontal position of the light source.
     * @param y Vertical position of the light source.
     */
    void update(float x, float y);

    /**
     * @brief Draws the darkness overlay over the rendered scene.
     */
    void render();

    /**
     * @brief Returns the light intensity at a screen position.
     *
     * Computed analytically with the same radial model and smoothstep
     * falloff used to build the darkness overlay; the overlay texture is
     * never sampled.
     *
     * @param screenPosition Position in screen coordinates.
     * @return 1.0f at the light source, decreasing smoothly with the
     * distance, and 0.0f at or beyond LIGHT_RADIUS.
     */
    float getLightIntensity(const Vector2& screenPosition) const;

  private:
    /**
     * @brief Smoothstep falloff shared by the overlay and intensity queries.
     *
     * @param dx Horizontal offset from the light source, in pixels.
     * @param dy Vertical offset from the light source, in pixels.
     * @return 0.0f at the light source, 1.0f at or beyond LIGHT_RADIUS.
     */
    static float computeFalloff(float dx, float dy);

    /**
     * @brief Generates the radial darkness mask.
     */
    void generateOverlay();

    SDL_Renderer* renderer = nullptr;
    SDL_Texture* overlayTexture = nullptr;
    SDL_PixelFormat* pixelFormat = nullptr;

    std::vector<Uint32> pixels;

    int width = 0;
    int height = 0;

    float lightX = 0.0f;
    float lightY = 0.0f;

    static constexpr float LIGHT_RADIUS = 160.0f;
    static constexpr Uint8 MAX_DARKNESS_ALPHA = 220;
};

#endif // FAIRY_LIGHTS_LIGHTING_SYSTEM_H
