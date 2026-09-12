#include "Game.h"

#include <iostream>

Game::Game()
    : running(false),
      window(nullptr),
      renderer(nullptr) { }

Game::~Game() {
  if (renderer != nullptr) {
    SDL_DestroyRenderer(renderer);
  }

  if (window != nullptr) {
    SDL_DestroyWindow(window);
  }

  SDL_Quit();
}

bool Game::initialize() {
  /*
   * Initialize only the SDL subsystem currently required by
   * Fairy Lights.
   */
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::cerr << "Failed to initialize SDL: "
              << SDL_GetError()
              << std::endl;

    return false;
  }

  /*
   * Create the main application window.
   */
  window = SDL_CreateWindow(
    "Fairy Lights",
    SDL_WINDOWPOS_CENTERED,
    SDL_WINDOWPOS_CENTERED,
    800,
    600,
    SDL_WINDOW_SHOWN
  );

  if (window == nullptr) {
    std::cerr << "Failed to create SDL window: "
              << SDL_GetError()
              << std::endl;
    
    SDL_Quit();

    return false;
  }

  /*
   * Create the renderer used by the game.
   */
  renderer = SDL_CreateRenderer(
    window,
    -1,
    SDL_RENDERER_ACCELERATED
  );

  if (renderer == nullptr) {
    std::cerr << "Failed to create SDL renderer: "
              << SDL_GetError()
              << std::endl;

    SDL_DestroyWindow(window);
    window = nullptr;

    SDL_Quit();
    
    return false;
  }

  running = true;

  return true;
}

int Game::run() {
  if (!initialize()) {
    return 1;
  }

  while (running) {
    processEvents();
    update();
    render();
  }

  return 0;
}

void Game::processEvents() {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      running = false;
    }
  }
}

void Game::update() {
  /*
   * Gameplay and simulation logic will be implemented here.
   *
   * At the current prototype stage there is nothing to update.
   */
}

void Game::render() {
  /*
   * Clear the previous frame using opaque black.
   */
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

  SDL_RenderClear(renderer);

  /*
   * Draw the current test world.
   */
  for (int y = 0; y < WORLD_HEIGHT; ++y) {
    for (int x = 0; x < WORLD_WIDTH; ++x) {
      drawIsometricTile(x,y);
    }
  }

  /*
   * Present the completed frame to the display.
   */
  SDL_RenderPresent(renderer);
}

Vector2 Game::worldToScreen(float x, float y) const {
  /*
   * Isometric projection:
   * 
   *    screenX = originX + (x - y) * tileWidth / 2
   *    screenY = originY + (x + y) * tileHeight / 2
   * 
   * The origin is positioned near the upper-middle part of the
   * screen so that the test world remains visible.
   */
  constexpr float originX = 400.0f;
  constexpr float originY = 80.0f;

  Vector2 screenPosition;

  screenPosition.x = originX + (x - y) * (TILE_WIDTH / 2.0f);
  screenPosition.y = originY + (x + y) * (TILE_HEIGHT / 2.0f);

  return screenPosition;
}

void Game::drawIsometricTile(int x, int y) {
  const Vector2 center = worldToScreen(
    static_cast<float>(x),
    static_cast<float>(y)
  );

  /*
   * An isometric tile is represented as a diamond.
   *
   *              top
   *               ▲
   *              / \
   *             /   \
   * left ◄──────     ──────► right
   *             \   /
   *              \ /
   *               ▼
   *             bottom
   */
  const SDL_Point points[] = {
    {
      static_cast<int>(center.x),
      static_cast<int>(center.y - TILE_HEIGHT / 2),
    },
    {
      static_cast<int>(center.x + TILE_WIDTH / 2),
      static_cast<int>(center.y),
    },
    {
      static_cast<int>(center.x),
      static_cast<int>(center.y + TILE_HEIGHT / 2)
    },
    {
      static_cast<int>(center.x - TILE_WIDTH / 2),
      static_cast<int>(center.y)
    },
    {
      static_cast<int>(center.x),
      static_cast<int>(center.y - TILE_HEIGHT / 2)
    }
  };

  /*
   * Draw only the outline for now.
   *
   * Using outlines instead of filled tiles makes the coordinate
   * system easier to inspect while developing the foundation.
   */
  SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
  SDL_RenderDrawLines(renderer, points, 5);
}
