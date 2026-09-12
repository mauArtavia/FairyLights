#include <iostream>

#include <SDL2/SDL.h>

/**
 * Entry point of Fairy Lights.
 *
 * The current prototype is intentionally minimal: it initializes SDL, creates
 * the game's window and renderer, runs the main event loop, and releases every
 * resource before exiting.
 *
 * As the project grows, game-specific responsibilities will gradually move out
 * of this function and into dedicated classes and systems.
 *
 * @return 0 if the application exits normally, 1 if initialization fails.
 */
int main() {
  /*
   * Initialize SDL's video subsystem.
   *
   * SDL must be initialized before creating a window or using any functionality
   * that depends on the video subsystem.
   *
   * At this stage, Fairy Lights does not initialize SDL's audio, joystick, or
   * other subsystems because they are not needed yet.
   */
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::cerr << "Failed to initialize SDL: "
              << SDL_GetError()
              << std::endl;
    return 1;
  }

  /*
   * Create the game's main window.
   *
   * The prototype currently uses a fixed 800x600 resolution. This value is
   * intentionally kept simple until we have a functional prototype and can
   * determine the actual requirements of the game.
   */
  SDL_Window* window = SDL_CreateWindow(
    "Fairy Lights",
    SDL_WINDOWPOS_CENTERED,
    SDL_WINDOWPOS_CENTERED,
    800,
    600,
    SDL_WINDOW_SHOWN
  );

  /*
   * Creating a window can fail, for example if the underlying video system
   * cannot provide the requested resources.
   *
   * We must validate the window before attempting to create anything that
   * depends on it.
   */
  if (window == nullptr) {
    std::cerr << "Failed to create SDL window: "
              << SDL_GetError()
              << std::endl;
    
    SDL_Quit();
    return 1;
  }

  /*
   * Create the renderer responsible for drawing Fairy Lights.
   *
   * The renderer abstracts the graphics backend from the game. SDL will select
   * an appropriate rendering driver when -1 is used.
   *
   * SDL_RENDERER_ACCELERATED requests hardware acceleration when an appropriate
   * renderer is available.
   */
  SDL_Renderer* renderer = SDL_CreateRenderer(
    window,
    -1,
    SDL_RENDERER_ACCELERATED
  );

  /*
   * The renderer is required for all drawing operations. If its creation fails,
   * the window must be destroyed before shutting SDL down.
   */
  if (renderer == nullptr) {
    std::cerr << "Failed to create SDL renderer: "
              << SDL_GetError()
              << std::endl;
    
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 1;
  }

  /*
   * Main application loop.
   *
   * For now, the loop only processes SDL events and renders a black frame.
   * Later this will evolve into the core game loop:
   *
   *     Input → Update → Render
   *
   * Keeping the loop alive is what allows the application to continuously
   * respond to user input and update the game state.
   */
  bool running = true;

  while (running) {
    /*
     * Process all pending events.
     *
     * SDL_Event is a union-like structure that can represent different types
     * of events, such as window events, keyboard input, mouse input, and
     * controller input.
     */
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
      /*
       * SDL_QUIT is generated when the user requests that the application
       * window be closed.
       */
      if (event.type == SDL_QUIT) {
        running = false;
      }
    }

    /*
     * Set the color used when clearing the renderer.
     *
     * RGBA values are in the range 0-255.
     *
     * (0, 0, 0, 255) represents opaque black.
     *
     * The game is intentionally rendered completely black at this stage
     * because the lighting system does not exist yet.
     */
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    /*
     * Clear the current frame using the previously selected color.
     *
     * Every frame starts from a known state. This will become important once
     * we begin drawing the player, room, lighting, enemies, and other game
     * objects.
     */
    SDL_RenderClear(renderer);

    /*
     * Present the completed frame to the window.
     *
     * SDL uses a back buffer for rendering. RenderPresent()
     * makes the completed frame visible to the user.
     */
    SDL_RenderPresent(renderer);
  }

  /*
   * Release resources in the reverse order in which they were created.
   *
   * The renderer depends on the window, so it must be destroyed first. SDL
   * itself is shut down last.
   */
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);

  /*
   * Shut down the SDL subsystems initialized by SDL_Init().
   */
  SDL_Quit();

  return 0;
}