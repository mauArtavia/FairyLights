#ifndef FAIRY_LIGHTS_GAME_H
#define FAIRY_LIGHTS_GAME_H

#include "Lantern.h"
#include "Vector2.h"
#include "objects/Exit.h"
#include "objects/RechargeCrystal.h"
#include "objects/Switch.h"
#include "systems/InteractionSystem.h"
#include "systems/LightingSystem.h"

#include <SDL2/SDL.h>
#include <vector>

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
     * @brief Function that returns the current keyboard state.
     *
     * Same signature as SDL_GetKeyboardState: it returns an array indexed
     * by SDL_Scancode, where a non-zero value means the key is held.
     */
    using KeyboardStateSource = const Uint8* (*)(int*);

    /**
     * @brief Constructs a Game instance.
     *
     * The constructor only establishes the initial object state.
     * SDL resources are initialized explicity through initialize().
     *
     * @param keyboardStateSource Function used to read the held movement
     * keys. The game uses SDL_GetKeyboardState; the automated tests pass
     * their own function, since SDL does not update its keyboard state
     * from simulated events.
     */
    explicit Game(
        KeyboardStateSource keyboardStateSource = SDL_GetKeyboardState);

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

    /**
     * @brief Runs a single iteration of the game loop.
     *
     * Processes the pending events, updates the gameplay unless it is
     * paused (manually or automatically), the restart confirmation is open,
     * or the events require skipping this frame's update (see
     * processEvents()), and renders the frame. run() calls it once per
     * frame with the measured frame time.
     *
     * Requires a successful call to initialize().
     *
     * @param deltaTime Time covered by this frame, in seconds.
     * @return true if the game keeps running, false once it should end.
     */
    bool runFrame(float deltaTime);

  private:
    /**
     * @brief Processes pending SDL events.
     *
     * Once a restart confirmation is confirmed or cancelled, the remaining
     * key events of the same call are ignored; SDL_QUIT and window events
     * are still handled.
     *
     * @return true if this frame's gameplay update must be skipped even if
     * the game is no longer paused: a restart confirmation was confirmed or
     * cancelled, or the automatic pause was active at some point while
     * processing the events. In the latter case the frame time may include
     * time the window spent inactive, which must never be drained.
     */
    bool processEvents();

    /**
     * @brief Tracks the window state behind the automatic pause.
     *
     * Losing the focus or minimizing the window sets its reason; gaining
     * the focus clears only the focus reason, and restoring or maximizing
     * the window clears only the minimized reason. Repeated events are
     * harmless, and other window events are ignored.
     *
     * @param event The window event to handle.
     */
    void handleWindowEvent(const SDL_WindowEvent& event);

    /**
     * @brief Indicates whether the game is paused because the window is
     * inactive: it has lost the focus or is minimized.
     */
    bool isAutoPaused() const;

    /**
     * @brief Updates the gameplay state for the current frame.
     *
     * Drains the lantern and updates the player, lighting, mechanisms
     * and exit. It is skipped entirely while the game is paused, manually
     * or automatically, or the
     * restart confirmation is open.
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
     * @brief Draws the exit threshold, reflecting its lock state.
     */
    void drawExit();

    /**
     * @brief Returns the color used to draw the exit in its current state.
     */
    SDL_Color getExitColor() const;

    /**
     * @brief Draws the recharge crystals that have not been collected.
     *
     * Each crystal is a diamond in its color with a halo around it. Both
     * keep a minimum brightness in the dark and grow brighter with the
     * light the crystal receives from the lantern. They are drawn above
     * the darkness overlay, so they stay visible without lighting anything
     * else. Crystals whose halo lies entirely outside the visible area are
     * skipped.
     */
    void drawCrystals();

    /**
     * @brief Draws a soft elliptical glow as a radial gradient.
     *
     * The glow fades from the given alpha at its center to fully
     * transparent at its edge. It is purely visual: it never changes the
     * lighting system or any light query. The renderer's blend mode is
     * restored afterwards. If the blend mode cannot be read or set, the
     * glow is skipped and the blend mode is left unchanged.
     *
     * @param centerX Horizontal center of the glow, in screen pixels.
     * @param centerY Vertical center of the glow, in screen pixels.
     * @param radiusX Horizontal radius of the glow, in screen pixels.
     * @param radiusY Vertical radius of the glow, in screen pixels.
     * @param color Glow color; its alpha is ignored.
     * @param alpha Opacity at the center of the glow.
     */
    void drawRadialGlow(int centerX, int centerY, int radiusX, int radiusY,
                        SDL_Color color, Uint8 alpha);

    /**
     * @brief Draws the residual glow beneath the player.
     *
     * Only drawn while the lantern is depleted: a small warm ellipse on
     * the floor, centered at the player's feet, so the player's position
     * stays readable in total darkness. It is purely visual and never
     * reveals objects or enables interactions.
     */
    void drawResidualGlow();

    /**
     * @brief Draws the lantern energy HUD.
     *
     * A horizontal bar in the top-left corner, filled in proportion to the
     * lantern's current energy, with a mark at the low-energy threshold.
     * It reads the lantern's state while rendering and stores nothing.
     *
     * - Normal: light border and warm fill.
     * - Low energy: red border, warning fill and a "!" indicator.
     * - Depleted: empty bar with a dim red border and no indicator.
     */
    void drawHud();

    /**
     * @brief Returns the color used to draw a crystal of the given type.
     */
    static SDL_Color getCrystalColor(CrystalType type);

    /**
     * @brief Updates the player's position based on keyboard input.
     */
    void updatePlayer();

    /**
     * @brief Moves the lantern light to the player's current position.
     *
     * Also passes the lantern's current intensity, so the light dims as
     * its energy drains. Called right after the lantern and the player
     * update, so every lighting query made afterwards (visibility,
     * interaction) matches the current frame.
     */
    void updateLighting();

    /**
     * @brief Returns the light intensity at a world position.
     *
     * Converts the position to screen coordinates and queries the
     * lighting system.
     *
     * @param worldPosition Position in world coordinates.
     * @return Normalized light intensity in [0, 1].
     */
    float getLightIntensityAt(const Vector2& worldPosition) const;

    /**
     * @brief Indicates whether an object receives enough light to be seen.
     */
    bool isVisible(const InteractiveObject& object) const;

    /**
     * @brief Applies the room mechanism rules to the room objects.
     *
     * Currently the exit is unlocked while the switch is active and
     * locked while it is inactive. Switch and Exit do not know about
     * each other; this coordination lives only here.
     */
    void updateMechanisms();

    /**
     * @brief Handles the outcome of interactions with the room exit.
     *
     * Gives feedback after a locked attempt and ends the game once the
     * player has escaped. Proximity alone never ends the game.
     */
    void checkExit();

    /**
     * @brief Recharges the lantern for every crystal just collected.
     *
     * Called right after an interaction. Each collected crystal recovers
     * its fraction of the missing energy, and the lighting is updated at
     * once so it reflects the new energy even if the game pauses before
     * the next update.
     */
    void collectCrystals();

    /**
     * @brief Restores the room to its initial state.
     *
     * Restores the player position, the lantern energy, the switch, the
     * exit, the recharge crystals, the locked-exit feedback and the manual
     * pause, then updates the lighting so the next frame already reflects
     * them. The room objects are reset in place, so the pointers to them
     * stay valid. The automatic pause is kept, since it follows the
     * window state.
     */
    void restartRoom();

    /**
     * @brief Opens or closes the restart confirmation.
     *
     * While it is open, the window title shows the confirmation prompt;
     * closing it restores the regular title.
     *
     * @param open true to open the confirmation, false to close it.
     */
    void setRestartConfirmationOpen(bool open);

    /**
     * @brief Indicates whether the game loop should continue running.
     */
    bool running;

    /**
     * @brief Indicates whether the player paused the game with P.
     *
     * While paused, events are still processed and frames are still
     * rendered, but gameplay updates and interactions are skipped. It is
     * independent of the automatic pause: only P and a room restart change
     * it.
     */
    bool manuallyPaused = false;

    /**
     * @brief Indicates whether the window has lost the keyboard focus.
     *
     * One of the two reasons for the automatic pause. The window is assumed
     * to be focused until SDL reports otherwise.
     */
    bool windowFocusLost = false;

    /**
     * @brief Indicates whether the window is minimized.
     *
     * The other reason for the automatic pause. It is tracked apart from the
     * focus, so regaining the focus never resumes a minimized window.
     */
    bool windowMinimized = false;

    /**
     * @brief Indicates whether the restart confirmation is open.
     *
     * While open, only Enter (confirm) and Esc (cancel) are handled and
     * gameplay updates are skipped. It is independent of both pauses, so
     * cancelling keeps the pause state from before it was opened.
     */
    bool restartConfirmationOpen = false;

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
     * @brief The player's lantern and its energy supply.
     */
    Lantern lantern;

    /**
     * @brief Non-owning pointer to the room switch.
     *
     * The switch is owned by interactionSystem. Game keeps this pointer
     * only to read the switch state for drawing and for coordinating
     * the room mechanisms. It must not be
     * deleted through this pointer, nor used after interactionSystem
     * destroys the object.
     */
    Switch* roomSwitch = nullptr;

    /**
     * @brief Non-owning pointer to the room exit.
     *
     * Same ownership rules as roomSwitch: the exit is owned by
     * interactionSystem and Game only reads and coordinates its state.
     */
    Exit* roomExit = nullptr;

    /**
     * @brief Non-owning pointers to the room's recharge crystals.
     *
     * Same ownership rules as roomSwitch: the crystals are owned by
     * interactionSystem, which never removes them, so the pointers stay
     * valid for the lifetime of Game.
     */
    std::vector<RechargeCrystal*> crystals;

    /**
     * @brief Remaining time of the locked-exit feedback, in seconds.
     */
    float lockedFeedbackTimer = 0.0f;

    /**
     * @brief Regular title of the game window.
     */
    static constexpr const char* WINDOW_TITLE = "Fairy Lights";

    /**
     * @brief Window title shown while the restart confirmation is open.
     */
    static constexpr const char* RESTART_CONFIRMATION_TITLE =
        "Restart room? Enter: confirm | Esc: cancel";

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
     * @brief World position of the exit interaction point.
     *
     * The exit tile is part of the wall, which the player cannot reach,
     * so the exit object sits on the floor tile right in front of it.
     */
    static constexpr float EXIT_OBJECT_X = EXIT_X - 1.0f;

    /**
     * @brief World Y coordinate of the exit interaction point.
     */
    static constexpr float EXIT_OBJECT_Y = static_cast<float>(EXIT_Y);

    /**
     * @brief Duration of the locked-exit visual feedback, in seconds.
     */
    static constexpr float LOCKED_FEEDBACK_DURATION = 0.4f;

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
     * @brief X coordinate of the room's recharge crystal.
     *
     * Placed in a corner of the playable area, away from the player's
     * starting position, the switch and the exit.
     */
    static constexpr float CRYSTAL_X = 1.5f;

    /**
     * @brief Y coordinate of the room's recharge crystal.
     */
    static constexpr float CRYSTAL_Y = 1.5f;

    /**
     * @brief Brightness of a crystal that receives no light, from 0 to 1.
     *
     * Its brightness grows linearly with the received light, up to its
     * full color when fully lit.
     */
    static constexpr float CRYSTAL_MIN_BRIGHTNESS = 0.4f;

    /**
     * @brief Radius of a crystal's halo, in screen pixels.
     */
    static constexpr int CRYSTAL_HALO_RADIUS = 24;

    /**
     * @brief Opacity at the center of the halo of an unlit crystal.
     */
    static constexpr float CRYSTAL_HALO_MIN_ALPHA = 70.0f;

    /**
     * @brief Opacity at the center of the halo of a fully lit crystal.
     */
    static constexpr float CRYSTAL_HALO_MAX_ALPHA = 180.0f;

    /**
     * @brief Number of triangles used to draw a radial glow.
     */
    static constexpr int RADIAL_GLOW_SEGMENTS = 24;

    /**
     * @brief Horizontal radius of the player's residual glow, in pixels.
     */
    static constexpr int RESIDUAL_GLOW_RADIUS_X = 22;

    /**
     * @brief Vertical radius of the player's residual glow, in pixels.
     *
     * Half the horizontal radius, so the glow lies flat on the floor of
     * the isometric view.
     */
    static constexpr int RESIDUAL_GLOW_RADIUS_Y = 11;

    /**
     * @brief Opacity at the center of the player's residual glow.
     */
    static constexpr Uint8 RESIDUAL_GLOW_ALPHA = 90;

    /**
     * @brief Color of the player's residual glow.
     */
    static constexpr SDL_Color RESIDUAL_GLOW_COLOR{255, 200, 120, 255};

    /**
     * @brief Left edge of the energy bar, in screen pixels.
     */
    static constexpr int HUD_X = 16;

    /**
     * @brief Top edge of the energy bar, in screen pixels.
     */
    static constexpr int HUD_Y = 16;

    /**
     * @brief Width of the energy bar, border included, in pixels.
     */
    static constexpr int HUD_WIDTH = 200;

    /**
     * @brief Height of the energy bar, border included, in pixels.
     */
    static constexpr int HUD_HEIGHT = 14;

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

    /**
     * @brief Function used to read the held movement keys.
     */
    KeyboardStateSource keyboardStateSource;
};

#endif // FAIRY_LIGHTS_GAME_H
