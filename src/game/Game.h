#ifndef FAIRY_LIGHTS_GAME_H
#define FAIRY_LIGHTS_GAME_H

#include "Vector2.h"
#include "objects/Switch.h"
#include "systems/InteractionSystem.h"
#include "systems/LightingSystem.h"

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
     * @brief Converts world coordinates into screen coordinates.
     *
     * The game uses a 2D isometric projection. World coordinates are
     * kept independent from the actual screen resolution.
     *
     * @param x X coordinate in the world.
     * @param y Y coordinate in the world.
     * @return Corresponding screen position.
     */
    Vector2 worldToScreen(float x, float y) const;

    /**
     * @brief Player position in world coordinates.
     */
    Vector2 playerPosition;

    /**
     * @brief Draws a single isometric tile.
     *
     * @param x X coordinate of the tile in the world.
     * @param y Y coordinate of the tile in the world.
     */
    void drawIsometricTile(int x, int y);

    /**
     * @brief Draws the player at its current world position.
     */
    void drawPlayer();

    /**
     * @brief Draws the room switch, reflecting its current state.
     */
    void drawSwitch();

    /**
     * @brief Updates the player's position based on keyboard input.
     */
    void updatePlayer();

    /**
     * @brief Checks whether the player has reached the room exit.
     */
    void checkExit();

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

    /**
     * @brief Manages dynamic lighting and environmental darkness.
     */
    LightingSystem lightingSystem;

    /**
     * @brief Manages interactive objects and resolves player interactions.
     */
    InteractionSystem interactionSystem;

    /**
     * @brief Non-owning pointer to the room switch.
     *
     * The switch is owned by interactionSystem. Game keeps this pointer
     * only to read the switch state when drawing it. It must not be
     * deleted through this pointer, nor used after interactionSystem
     * destroys the object.
     */
    Switch* roomSwitch = nullptr;

    /**
     * @brief Width of an isometric tile in the screen pixels.
     */
    static constexpr int TILE_WIDTH = 64;

    /**
     * @brief Height of an isometric tile in the screen pixels.
     */
    static constexpr int TILE_HEIGHT = 32;

    /**
     * @brief Width of the first test room in world tiles.
     */
    static constexpr int ROOM_WIDTH = 8;

    /**
     * @brief Height of the first test room in tiles.
     */
    static constexpr int ROOM_HEIGHT = 6;

    /**
     * @brief Height of the room walls in screen pixels.
     */
    static constexpr int WALL_HEIGHT = 32;

    /**
     * @brief Initial X coordinate of the player in the room.
     */
    static constexpr float PLAYER_START_X = ROOM_WIDTH / 2.0f;

    /**
     * @brief Initial Y coordinate of the player in the room.
     */
    static constexpr float PLAYER_START_Y = ROOM_HEIGHT / 2.0f;

    /**
     * @brief X coordinate of the room exit.
     */
    static constexpr int EXIT_X = ROOM_WIDTH - 1;

    /**
     * @brief Y coordinate of the room exit.
     */
    static constexpr int EXIT_Y = ROOM_HEIGHT / 2;

    /**
     * @brief X coordinate of the room switch.
     *
     * Placed close to the player's starting position so it is within
     * interaction range, without overlapping the player or the exit.
     */
    static constexpr float SWITCH_X = PLAYER_START_X - 0.5f;

    /**
     * @brief Y coordinate of the room switch.
     */
    static constexpr float SWITCH_Y = PLAYER_START_Y + 0.5f;

    /**
     * @brief Minimum X coordinate the player can occupy.
     */
    static constexpr float PLAYER_MIN_X = 1.0f;

    /**
     * @brief Maximum X coordinate the player can occupy.
     */
    static constexpr float PLAYER_MAX_X = ROOM_WIDTH - 2.0f;

    /**
     * @brief Minimum Y coordinate the player can occupy.
     */
    static constexpr float PLAYER_MIN_Y = 1.0f;

    /**
     * @brief Maximum Y coordinate the player can occupy.
     */
    static constexpr float PLAYER_MAX_Y = ROOM_HEIGHT - 2.0f;

    /**
     * @brief Time elapsed since the previous frame, in seconds.
     */
    float deltaTime;
};

#endif // FAIRY_LIGHTS_GAME_H
