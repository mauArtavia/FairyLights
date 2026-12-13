#include "LightingSystem.h"

#include "../Log.h"

#include <algorithm>
#include <cmath>

bool LightingSystem::initialize(SDL_Renderer* renderer, int width, int height) {
  if (renderer == nullptr || width <= 0 || height <= 0) { return false; }

  this->renderer = renderer;
  this->width = width;
  this->height = height;

  pixelFormat = SDL_AllocFormat(SDL_PIXELFORMAT_RGBA8888);

  if (pixelFormat == nullptr) {
    shutdown();
    return false;
  }

  overlayTexture =
      SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
                        SDL_TEXTUREACCESS_STREAMING, width, height);

  if (overlayTexture == nullptr) {
    shutdown();
    return false;
  }

  if (SDL_SetTextureBlendMode(overlayTexture, SDL_BLENDMODE_BLEND) != 0) {
    shutdown();
    return false;
  }

  pixels.resize(static_cast<std::size_t>(width) * height);

  FL_LOG_DEBUG("Lighting", "Initialized: " << width << "x" << height
                                           << ", radius " << LIGHT_RADIUS
                                           << ".");

  return true;
}

void LightingSystem::shutdown() {
  if (overlayTexture != nullptr) {
    SDL_DestroyTexture(overlayTexture);
    overlayTexture = nullptr;
  }

  if (pixelFormat != nullptr) {
    SDL_FreeFormat(pixelFormat);
    pixelFormat = nullptr;
  }

  pixels.clear();

  renderer = nullptr;
  width = 0;
  height = 0;
}

void LightingSystem::update(float x, float y, float intensity) {
  lightX = x;
  lightY = y;

  /*
   * NaN fails the comparison, so it becomes 0 like any non-positive
   * value.
   */
  sourceIntensity = intensity > 0.0f ? std::min(intensity, 1.0f) : 0.0f;

  generateOverlay();
}

float LightingSystem::computeFalloff(float dx, float dy) {
  constexpr float inverseRadius = 1.0f / LIGHT_RADIUS;

  const float distance = std::sqrt(dx * dx + dy * dy);

  const float t = std::clamp(distance * inverseRadius, 0.0f, 1.0f);

  return t * t * (3.0f - 2.0f * t);
}

float LightingSystem::computeIntensity(float dx, float dy) const {
  return sourceIntensity * (1.0f - computeFalloff(dx, dy));
}

float LightingSystem::getLightIntensity(const Vector2& screenPosition) const {
  return computeIntensity(screenPosition.x - lightX, screenPosition.y - lightY);
}

void LightingSystem::generateOverlay() {
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const float dx = static_cast<float>(x) - lightX;
      const float dy = static_cast<float>(y) - lightY;

      const float intensity = computeIntensity(dx, dy);

      const Uint8 alpha =
          static_cast<Uint8>((1.0f - intensity) * MAX_DARKNESS_ALPHA);

      pixels[static_cast<std::size_t>(y) * width + x] =
          SDL_MapRGBA(pixelFormat, 0, 0, 0, alpha);
    }
  }
}

void LightingSystem::render() {
  if (overlayTexture == nullptr) { return; }

  if (SDL_UpdateTexture(overlayTexture, nullptr, pixels.data(),
                        width * static_cast<int>(sizeof(Uint32))) != 0) {
    SDL_LogError(SDL_LOG_CATEGORY_RENDER,
                 "Failed to update lighting texture: %s", SDL_GetError());
    return;
  }

  if (SDL_RenderCopy(renderer, overlayTexture, nullptr, nullptr) != 0) {
    SDL_LogError(SDL_LOG_CATEGORY_RENDER,
                 "Failed to render lighting overlay: %s", SDL_GetError());
  }
}
