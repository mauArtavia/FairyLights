#ifndef FAIRY_LIGHTS_GAME_H
#define FAIRY_LIGHTS_GAME_H

#include <SDL2/SDL.h>

/**
 * @class Game
 * @brief Controls the main lifecycle and execution of Fairy Lights.
 * 
 * The Game class is responsible for initializing SDL, managing the
 * application's window and renderer, running the main game loop,
 * and releasing the resources acquire during initialization.
 * 
 * Game-specific systems will be introduced gradually as the prototype
 * evolves. The class should remain responsible for coordinating the
 * game rather than implementing every individual system itself.
 */
class Game {
  public:
    /**
     * @brief Constructs a Game instance.
     * 
     * The constructor only establishes the initial object state.
     * SDL resources are initialized explicity through initialize().
     */
    Game();

    /**
     * @brief Releases resources owned by the Game instance.
     */
    ~Game();

    /**
     * @brief Initializes SDL and creates the game window and renderer.
     * 
     * @return true if initialization succeds, false otherwise.
     */
    bool initialize();

    /**
     * @brief Runs the main game loop.
     * 
     * The loop continously processes events and renders frames
     * until the application receives a request to close.
     * 
     * @return 0 when the game exits normally.
     */
    int run();
  
  private:
    /**
     * @brief Processes pending SDL events.
     */
    void processEvents();

    /**
     * @brief Updates the game state.
     * 
     * This method is intentionally empty during the current prototype
     * stage. Gameplay logic will be introduced here later.
     */
    void update();

    /**
     * @brief Renders the current game state.
     */
    void render();

    /**
     * @brief Indicates whether the game loop should continue running.
     */
    bool running;

    /**
     * @brief Main application window.
     */
    SDL_Window* window;

    /**
     * @brief Renderer used to draw the game.
     */
    SDL_Renderer* renderer;
};

#endif  // sFAIRY_LIGHTS_GAME_H