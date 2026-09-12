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
    window == nullptr;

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
   * Present the completed frame to the display.
   */
  SDL_RenderPresent(renderer);
}
