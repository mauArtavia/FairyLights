#ifndef FAIRY_LIGHTS_LIGHTING_SYSTEM_H
#define FAIRY_LIGHTS_LIGHTING_SYSTEM_H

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

  private:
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
