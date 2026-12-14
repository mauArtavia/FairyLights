#include "TestSupport.h"
#include "game/Game.h"
#include "game/Lantern.h"
#include "game/Vector2.h"

#include <SDL2/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

/*
 * Integration tests for Game.
 *
 * Each case drives a real Game frame by frame through its public API:
 * initialize() and runFrame() with a controlled frame time. SDL runs with
 * its dummy video driver and the software renderer, so no display or GPU
 * is needed. Single-press actions (E, P, R, Enter, Esc, window close) and
 * window focus and minimize changes are simulated SDL events; held
 * movement keys come from an injected keyboard state, since SDL does not
 * update its own keyboard state from simulated events.
 *
 * The game exposes no state getters, so the cases observe what a player
 * sees: the rendered frame, the window title and the console messages.
 * The helpers below centralize the room layout, the screen projection and
 * the pixel checks they rely on.
 */
namespace {

/*
 * ---------------------------------------------------------------------------
 * Room layout and screen geometry, as documented in Game.h.
 * ---------------------------------------------------------------------------
 */

constexpr int SCREEN_WIDTH = 800;
constexpr int SCREEN_HEIGHT = 600;

/**
 * @brief Frame time used for frames that move the player or interact.
 */
constexpr float FRAME = 1.0f / 60.0f;

const Vector2 PLAYER_START{4.0f, 3.0f};
const Vector2 SWITCH_POSITION{3.5f, 3.5f};
const Vector2 EXIT_POSITION{6.0f, 3.0f};
const Vector2 CRYSTAL_POSITION{1.5f, 1.5f};

/**
 * @brief Corner of the playable area nearest to the crystal.
 *
 * Holding A and W long enough always stops the player here, within
 * interaction range of the crystal.
 */
const Vector2 CRYSTAL_CORNER{1.0f, 1.0f};

/**
 * @brief Fraction of the missing energy recovered by the room's crystal.
 */
constexpr double CRYSTAL_RECOVERY = 0.25;

/**
 * @brief Time that always takes the player from any position to a wall of
 * the room along one axis, where the movement stops.
 */
constexpr float CROSS_ROOM_TIME = 4.0f;

struct ScreenPoint {
    int x;
    int y;
};

/**
 * @brief Projects a world position to the screen, as Game does.
 */
ScreenPoint toScreen(const Vector2& world) {
  return {static_cast<int>(400.0f + (world.x - world.y) * 32.0f),
          static_cast<int>(80.0f + (world.x + world.y) * 16.0f)};
}

/**
 * @brief Converts a screen position back to world coordinates.
 */
Vector2 toWorld(float screenX, float screenY) {
  const float difference = (screenX - 400.0f) / 32.0f;
  const float sum = (screenY - 80.0f) / 16.0f;

  return {(sum + difference) / 2.0f, (sum - difference) / 2.0f};
}

/*
 * Energy HUD: a bar at (16, 16), 200 x 14 pixels, whose fill starts at
 * x = 18 and is up to 196 pixels wide. The low-energy indicator sits at
 * x = 224, to the right of the bar.
 */
constexpr int HUD_BORDER_X = 16;
constexpr int HUD_FILL_X = 18;
constexpr int HUD_FILL_WIDTH = 196;
constexpr int HUD_ROW_Y = 23;
constexpr int HUD_INDICATOR_X = 225;
constexpr int HUD_INDICATOR_Y = 20;

/**
 * @brief Width of the HUD fill for the given energy, out of 100.
 *
 * The fill is rounded up, so any energy above zero shows at least one
 * pixel; a depleted lantern shows none.
 */
int expectedHudWidth(double energy) {
  if (energy <= 0.0) { return 0; }

  const int width =
      static_cast<int>(std::ceil(energy / 100.0 * HUD_FILL_WIDTH));

  return std::clamp(width, 1, HUD_FILL_WIDTH);
}

/*
 * ---------------------------------------------------------------------------
 * Color checks. They rely on the dominant hue of each element rather than
 * on exact values, since the darkness overlay dims the world.
 * ---------------------------------------------------------------------------
 */

struct Color {
    int r;
    int g;
    int b;
};

std::string describe(const Color& color) {
  return "(" + std::to_string(color.r) + ", " + std::to_string(color.g) + ", " +
         std::to_string(color.b) + ")";
}

/**
 * @brief Nothing was drawn there: the background stays black even under
 * the darkness overlay.
 */
bool isEmpty(const Color& c) {
  return c.r == 0 && c.g == 0 && c.b == 0;
}

bool isRed(const Color& c) {
  return c.r > 2 * c.g && c.r > 2 * c.b;
}

bool isGreen(const Color& c) {
  return 2 * c.g > 3 * c.r && c.g > c.b;
}

bool isBlue(const Color& c) {
  return 2 * c.b > 3 * c.r && c.b > c.g;
}

/**
 * @brief Yellow or amber, such as the active switch.
 */
bool isYellow(const Color& c) {
  return c.r > 2 * c.b && c.g > 2 * c.b;
}

bool isWhite(const Color& c) {
  return std::min({c.r, c.g, c.b}) >= 200;
}

/**
 * @brief Warm light, such as the residual glow, at any brightness.
 */
bool isWarmGlow(const Color& c) {
  return c.r > 30 && 2 * c.r > 3 * c.b;
}

/**
 * @brief Fill of the energy bar, in its normal or low-energy color.
 */
bool isHudFill(const Color& c) {
  return c.r >= 200 && c.b <= 150;
}

/*
 * ---------------------------------------------------------------------------
 * Rendered frames.
 * ---------------------------------------------------------------------------
 */

/**
 * @brief Copy of the last rendered frame.
 */
class Frame {
  public:
    explicit Frame(SDL_Renderer* renderer)
        : pixels(static_cast<std::size_t>(SCREEN_WIDTH * SCREEN_HEIGHT)) {
      valid = renderer != nullptr &&
              SDL_RenderReadPixels(
                  renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, pixels.data(),
                  SCREEN_WIDTH * static_cast<int>(sizeof(Uint32))) == 0;
    }

    bool isValid() const {
      return valid;
    }

    Color at(int x, int y) const {
      if (x < 0 || y < 0 || x >= SCREEN_WIDTH || y >= SCREEN_HEIGHT) {
        return {0, 0, 0};
      }

      const Uint32 pixel =
          pixels[static_cast<std::size_t>(y * SCREEN_WIDTH + x)];

      return {static_cast<int>((pixel >> 16) & 0xFF),
              static_cast<int>((pixel >> 8) & 0xFF),
              static_cast<int>(pixel & 0xFF)};
    }

    /**
     * @brief Width of the energy bar fill, in pixels; 0 when empty.
     */
    int hudWidth() const {
      int rightmost = -1;

      for (int x = HUD_FILL_X; x < HUD_FILL_X + HUD_FILL_WIDTH; ++x) {
        if (isHudFill(at(x, HUD_ROW_Y))) { rightmost = x; }
      }

      return rightmost < 0 ? 0 : rightmost - HUD_FILL_X + 1;
    }

    Color hudBorder() const {
      return at(HUD_BORDER_X, HUD_ROW_Y);
    }

    bool hudWarningShown() const {
      return isRed(at(HUD_INDICATOR_X, HUD_INDICATOR_Y));
    }

    /**
     * @brief Finds the player, a solid white 16 x 24 rectangle standing on
     * its world position.
     *
     * @return true and the player's world position if it is found.
     */
    bool findPlayer(Vector2& position) const {
      constexpr int PLAYER_WIDTH = 16;
      constexpr int PLAYER_HEIGHT = 24;

      int left = -1;
      int top = -1;
      int bottom = -1;

      for (int y = 0; y < SCREEN_HEIGHT; ++y) {
        int run = 0;

        for (int x = 0; x < SCREEN_WIDTH; ++x) {
          const Color c = at(x, y);
          run = std::min({c.r, c.g, c.b}) >= 250 ? run + 1 : 0;

          if (run == PLAYER_WIDTH) {
            const int start = x - PLAYER_WIDTH + 1;

            if (left < 0) {
              left = start;
              top = y;
            }

            if (start == left) { bottom = y; }

            break;
          }
        }
      }

      if (left < 0 || bottom - top + 1 != PLAYER_HEIGHT) { return false; }

      /*
       * Game truncates the rectangle's corner to whole pixels, so the
       * player's position lies within the pixel past the rectangle's
       * bottom center: its middle is the best estimate.
       */
      position = toWorld(static_cast<float>(left) + PLAYER_WIDTH / 2.0f + 0.5f,
                         static_cast<float>(bottom) + 1.5f);

      return true;
    }

    /**
     * @brief Sum of the brightness of a region lit by the lantern.
     *
     * The region lies to the right of the player and only contains world
     * geometry drawn beneath the darkness overlay, never the player, the
     * residual glow, the crystal or the HUD. For a fixed player position
     * and room state, it grows with the lantern's light.
     */
    long sceneBrightness(const Vector2& player) const {
      const ScreenPoint center = toScreen(player);

      long sum = 0;

      for (int y = center.y - 50; y <= center.y + 30; ++y) {
        for (int x = center.x + 28; x <= center.x + 100; ++x) {
          const Color c = at(x, y);
          sum += c.r + c.g + c.b;
        }
      }

      return sum;
    }

  private:
    std::vector<Uint32> pixels;
    bool valid = false;
};

/*
 * Screen points of the room elements.
 */

/**
 * @brief Center of the switch lever, drawn only while the switch is lit.
 */
Color switchLever(const Frame& frame) {
  const ScreenPoint base = toScreen(SWITCH_POSITION);
  return frame.at(base.x, base.y - 7);
}

/**
 * @brief Right corner of the exit threshold, drawn only while the exit is
 * lit.
 */
Color exitThreshold(const Frame& frame) {
  const ScreenPoint center = toScreen(EXIT_POSITION);
  return frame.at(center.x + 20, center.y);
}

/**
 * @brief Center of the crystal, drawn while it has not been collected.
 */
Color crystal(const Frame& frame) {
  const ScreenPoint base = toScreen(CRYSTAL_POSITION);
  return frame.at(base.x, base.y - 10);
}

/**
 * @brief Floor point right beneath the player's feet.
 */
Color playerFeet(const Frame& frame, const Vector2& player) {
  const ScreenPoint feet = toScreen(player);
  return frame.at(feet.x, feet.y + 3);
}

/*
 * ---------------------------------------------------------------------------
 * Game driver.
 * ---------------------------------------------------------------------------
 */

/**
 * @brief Keys reported as held by the injected keyboard state.
 */
std::array<Uint8, SDL_NUM_SCANCODES> heldKeys{};

const Uint8* injectedKeyboardState(int* numKeys) {
  if (numKeys != nullptr) { *numKeys = SDL_NUM_SCANCODES; }

  return heldKeys.data();
}

/**
 * @brief Owns a Game and drives it frame by frame.
 *
 * Each case creates its own driver. Game shuts SDL down when destroyed,
 * so nothing carries over between cases, even when a case fails or
 * throws.
 */
class GameDriver {
  public:
    GameDriver() : game(injectedKeyboardState) {
      heldKeys.fill(0);
    }

    ~GameDriver() {
      heldKeys.fill(0);
    }

    GameDriver(const GameDriver&) = delete;
    GameDriver& operator=(const GameDriver&) = delete;

    /**
     * @brief Initializes the game without a display or GPU.
     *
     * SDL clears its hints when it quits, so they are set again for every
     * game.
     */
    bool start() {
      SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
      SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software",
                              SDL_HINT_OVERRIDE);

      if (!game.initialize()) { return false; }

      for (Uint32 id = 1; id <= 64 && window == nullptr; ++id) {
        window = SDL_GetWindowFromID(id);
      }

      renderer = window != nullptr ? SDL_GetRenderer(window) : nullptr;

      return renderer != nullptr;
    }

    /**
     * @brief Runs one frame, capturing the game's console messages.
     *
     * @return true if the game keeps running.
     */
    bool frame(float deltaTime = FRAME) {
      struct Redirect {
          std::streambuf* previous;
          ~Redirect() {
            std::cout.rdbuf(previous);
          }
      } redirect{std::cout.rdbuf(output.rdbuf())};

      return game.runFrame(deltaTime);
    }

    /**
     * @brief Runs frames of the given length for the given time.
     *
     * @return true if the game kept running for the whole time.
     */
    bool advance(float seconds, float step) {
      const long frames = std::lround(seconds / step);

      for (long i = 0; i < frames; ++i) {
        if (!frame(step)) { return false; }
      }

      return true;
    }

    /**
     * @brief Queues a single key press, handled by the next frame.
     */
    void press(SDL_Scancode key) {
      for (const Uint32 type : {Uint32{SDL_KEYDOWN}, Uint32{SDL_KEYUP}}) {
        SDL_Event event{};
        event.type = type;
        event.key.windowID = window != nullptr ? SDL_GetWindowID(window) : 0;
        event.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.key.repeat = 0;
        event.key.keysym.scancode = key;
        SDL_PushEvent(&event);
      }
    }

    void requestClose() {
      SDL_Event event{};
      event.type = SDL_QUIT;
      SDL_PushEvent(&event);
    }

    /**
     * @brief Queues a window event, such as a focus or minimize change,
     * handled by the next frame.
     */
    void windowEvent(SDL_WindowEventID type) {
      SDL_Event event{};
      event.type = SDL_WINDOWEVENT;
      event.window.windowID = window != nullptr ? SDL_GetWindowID(window) : 0;
      event.window.event = static_cast<Uint8>(type);
      SDL_PushEvent(&event);
    }

    /**
     * @brief Holds the given movement keys for the given time, then
     * releases them.
     */
    bool move(std::initializer_list<SDL_Scancode> keys, float seconds) {
      for (const SDL_Scancode key : keys) { heldKeys[key] = 1; }

      const bool kept = advance(seconds, FRAME);

      for (const SDL_Scancode key : keys) { heldKeys[key] = 0; }

      return kept;
    }

    void hold(SDL_Scancode key) {
      heldKeys[key] = 1;
    }

    void release(SDL_Scancode key) {
      heldKeys[key] = 0;
    }

    Frame capture() const {
      return Frame(renderer);
    }

    std::string title() const {
      const char* title = window != nullptr ? SDL_GetWindowTitle(window) : "";
      return title != nullptr ? title : "";
    }

    bool printed(const std::string& message) const {
      return output.str().find(message) != std::string::npos;
    }

    void clearOutput() {
      output.str("");
    }

  private:
    Game game;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    std::ostringstream output;
};

/**
 * @brief Energy expected after the given time of active play.
 */
double energyAfter(double activeSeconds) {
  return std::max(0.0, 100.0 - static_cast<double>(Lantern::DRAIN_RATE) *
                                   activeSeconds);
}

constexpr const char* WINDOW_TITLE = "Fairy Lights";
constexpr const char* RESTART_TITLE =
    "Restart room? Enter: confirm | Esc: cancel";
constexpr const char* LOCKED_MESSAGE = "The exit is locked.";
constexpr const char* ESCAPED_MESSAGE = "You escaped the room!";

/**
 * @brief Tolerance, in world units, of a player position read from pixels.
 */
constexpr double POSITION_TOLERANCE = 0.06;

/**
 * @brief Tolerance, in pixels, of the HUD fill width.
 */
constexpr double HUD_TOLERANCE = 1.0;

#define FL_REQUIRE_START(context, driver)                                      \
  do {                                                                         \
    if (!(driver).start()) {                                                   \
      (context).fail(__FILE__, __LINE__,                                       \
                     std::string("game failed to start: ") + SDL_GetError());  \
      return;                                                                  \
    }                                                                          \
  } while (0)

#define FL_CHECK_PLAYER_AT(context, frame, expected)                           \
  do {                                                                         \
    Vector2 flPlayer{-1.0f, -1.0f};                                            \
    FL_CHECK(context, (frame).findPlayer(flPlayer));                           \
    FL_CHECK_NEAR(context, flPlayer.x, (expected).x, POSITION_TOLERANCE);      \
    FL_CHECK_NEAR(context, flPlayer.y, (expected).y, POSITION_TOLERANCE);      \
  } while (0)

#define FL_CHECK_COLOR(context, predicate, color)                              \
  do {                                                                         \
    const Color flColor = (color);                                             \
    if (!predicate(flColor)) {                                                 \
      (context).fail(__FILE__, __LINE__,                                       \
                     #predicate "(" #color ") failed for " +                   \
                         describe(flColor));                                   \
    }                                                                          \
  } while (0)

#define FL_CHECK_NOT_COLOR(context, predicate, color)                          \
  do {                                                                         \
    const Color flColor = (color);                                             \
    if (predicate(flColor)) {                                                  \
      (context).fail(__FILE__, __LINE__,                                       \
                     "!" #predicate "(" #color ") failed for " +               \
                         describe(flColor));                                   \
    }                                                                          \
  } while (0)

/*
 * ---------------------------------------------------------------------------
 * Initialization.
 * ---------------------------------------------------------------------------
 */

void initialRoomState(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  FL_CHECK(context, driver.frame());

  const Frame frame = driver.capture();
  FL_CHECK(context, frame.isValid());

  // Full energy, without low-energy warning.
  FL_CHECK_EQ(context, frame.hudWidth(), HUD_FILL_WIDTH);
  FL_CHECK_COLOR(context, isWhite, frame.hudBorder());
  FL_CHECK(context, !frame.hudWarningShown());

  // The player stands at the start, without residual glow.
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);
  FL_CHECK_COLOR(context, isEmpty, playerFeet(frame, PLAYER_START));

  // Inactive switch, locked exit and an available crystal, all visible.
  FL_CHECK_NOT_COLOR(context, isEmpty, switchLever(frame));
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(frame));
  FL_CHECK_COLOR(context, isRed, exitThreshold(frame));
  FL_CHECK_COLOR(context, isBlue, crystal(frame));

  FL_CHECK_EQ(context, driver.title(), std::string(WINDOW_TITLE));
}

void lightingFollowsLanternEnergy(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  // The first frame already shows the light of a full lantern.
  driver.frame();
  const long full = driver.capture().sceneBrightness(PLAYER_START);

  driver.advance(200.0f, 1.0f); // energy 60
  const long medium = driver.capture().sceneBrightness(PLAYER_START);

  driver.advance(200.0f, 1.0f); // energy 20
  const long low = driver.capture().sceneBrightness(PLAYER_START);

  driver.advance(75.0f, 1.0f); // energy 5
  const long dim = driver.capture().sceneBrightness(PLAYER_START);

  driver.advance(25.0f, 1.0f); // depleted
  const long dark = driver.capture().sceneBrightness(PLAYER_START);

  FL_CHECK(context, full > medium);
  FL_CHECK(context, medium > low);
  FL_CHECK(context, low > dim);
  FL_CHECK(context, dim > dark);
}

/*
 * ---------------------------------------------------------------------------
 * Drain and pause.
 * ---------------------------------------------------------------------------
 */

void energyDrainsDuringPlay(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  FL_CHECK(context, driver.advance(10.0f, 0.5f));

  const int width = driver.capture().hudWidth();

  FL_CHECK(context, width < HUD_FILL_WIDTH);
  FL_CHECK_NEAR(context, width, expectedHudWidth(energyAfter(FRAME + 10.0)),
                HUD_TOLERANCE);
}

void pauseStopsDrainMovementAndInteraction(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  driver.press(SDL_SCANCODE_P);
  driver.frame();

  const Frame paused = driver.capture();

  // Neither time, movement nor interaction changes anything while paused.
  driver.hold(SDL_SCANCODE_D);
  driver.advance(50.0f, 1.0f);
  driver.press(SDL_SCANCODE_E);
  driver.frame();

  const Frame stillPaused = driver.capture();

  FL_CHECK_EQ(context, stillPaused.hudWidth(), paused.hudWidth());
  FL_CHECK_PLAYER_AT(context, stillPaused, PLAYER_START);
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(stillPaused));

  // Resuming drains and moves again.
  driver.release(SDL_SCANCODE_D);
  driver.press(SDL_SCANCODE_P);
  driver.advance(10.0f, 1.0f);

  const Frame resumed = driver.capture();

  FL_CHECK_NEAR(context, resumed.hudWidth(),
                expectedHudWidth(energyAfter(FRAME + 10.0)), HUD_TOLERANCE);
  FL_CHECK_PLAYER_AT(context, resumed, PLAYER_START);

  driver.move({SDL_SCANCODE_D}, 0.4f);
  FL_CHECK_PLAYER_AT(context, driver.capture(), (Vector2{5.0f, 3.0f}));
}

void restartConfirmationStopsDrain(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  driver.press(SDL_SCANCODE_R);
  driver.frame();

  FL_CHECK_EQ(context, driver.title(), std::string(RESTART_TITLE));

  const int widthWhileOpen = driver.capture().hudWidth();

  // While the confirmation is open, time, movement, pause and interaction
  // are ignored.
  driver.hold(SDL_SCANCODE_D);
  driver.advance(50.0f, 1.0f);
  driver.press(SDL_SCANCODE_P);
  driver.press(SDL_SCANCODE_E);
  driver.frame();
  driver.release(SDL_SCANCODE_D);

  Frame frame = driver.capture();

  FL_CHECK_EQ(context, frame.hudWidth(), widthWhileOpen);
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(frame));
  FL_CHECK_EQ(context, driver.title(), std::string(RESTART_TITLE));

  // Cancelling closes the confirmation. The frame that cancels skips the
  // update, however long it is.
  driver.hold(SDL_SCANCODE_D);
  driver.press(SDL_SCANCODE_ESCAPE);
  driver.frame(10.0f);
  driver.release(SDL_SCANCODE_D);

  frame = driver.capture();

  FL_CHECK_EQ(context, driver.title(), std::string(WINDOW_TITLE));
  FL_CHECK_EQ(context, frame.hudWidth(), widthWhileOpen);
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);

  // Play resumes unpaused.

  driver.advance(10.0f, 1.0f);

  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(FRAME + 10.0)), HUD_TOLERANCE);
}

void cancelledRestartKeepsPause(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  driver.press(SDL_SCANCODE_P);
  driver.frame();
  driver.press(SDL_SCANCODE_R);
  driver.frame();
  driver.press(SDL_SCANCODE_ESCAPE);
  driver.frame();

  const int pausedWidth = driver.capture().hudWidth();

  driver.advance(50.0f, 1.0f);

  FL_CHECK_EQ(context, driver.title(), std::string(WINDOW_TITLE));
  FL_CHECK_EQ(context, driver.capture().hudWidth(), pausedWidth);

  driver.press(SDL_SCANCODE_P);
  driver.advance(10.0f, 1.0f);

  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(FRAME + 10.0)), HUD_TOLERANCE);
}

void windowCloseEndsGame(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  FL_CHECK(context, driver.frame());

  driver.requestClose();

  FL_CHECK(context, !driver.frame());
}

/*
 * ---------------------------------------------------------------------------
 * Automatic pause.
 * ---------------------------------------------------------------------------
 */

/**
 * @brief Long frame time standing for a period with an inactive window.
 *
 * Draining it would remove 20 units, about 39 pixels of the HUD.
 */
constexpr float INACTIVE_TIME = 100.0f;

/**
 * @brief Checks that an inactive window stops drain, movement and
 * interaction, whatever the frame time.
 */
void checkInactiveWindowStopsPlay(test::TestContext& context,
                                  SDL_WindowEventID inactiveEvent) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  const int activeWidth = driver.capture().hudWidth();

  driver.windowEvent(inactiveEvent);
  driver.hold(SDL_SCANCODE_D);
  driver.frame(INACTIVE_TIME);
  driver.advance(50.0f, 1.0f);
  driver.press(SDL_SCANCODE_E);
  driver.frame();

  const Frame frame = driver.capture();

  FL_CHECK_EQ(context, frame.hudWidth(), activeWidth);
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(frame));
}

void focusLossStopsPlay(test::TestContext& context) {
  checkInactiveWindowStopsPlay(context, SDL_WINDOWEVENT_FOCUS_LOST);
}

void minimizeStopsPlay(test::TestContext& context) {
  checkInactiveWindowStopsPlay(context, SDL_WINDOWEVENT_MINIMIZED);
}

/**
 * @brief Checks that the active event resumes play after the inactive
 * one, without draining the frame that resumes.
 */
void checkActiveWindowResumesPlay(test::TestContext& context,
                                  SDL_WindowEventID inactiveEvent,
                                  SDL_WindowEventID activeEvent) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.windowEvent(inactiveEvent);
  driver.advance(50.0f, 1.0f);

  const int pausedWidth = driver.capture().hudWidth();

  // The frame that resumes may cover the whole inactive period: it neither
  // drains nor moves.
  driver.hold(SDL_SCANCODE_D);
  driver.windowEvent(activeEvent);
  driver.frame(INACTIVE_TIME);
  driver.release(SDL_SCANCODE_D);

  Frame frame = driver.capture();
  FL_CHECK_EQ(context, frame.hudWidth(), pausedWidth);
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);

  // Later frames drain and move normally.
  driver.advance(10.0f, 1.0f);
  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(FRAME + 10.0)), HUD_TOLERANCE);

  driver.move({SDL_SCANCODE_D}, 0.4f);
  FL_CHECK_PLAYER_AT(context, driver.capture(), (Vector2{5.0f, 3.0f}));

  driver.press(SDL_SCANCODE_E);
  FL_CHECK(context, driver.frame());
}

void focusGainResumesPlay(test::TestContext& context) {
  checkActiveWindowResumesPlay(context, SDL_WINDOWEVENT_FOCUS_LOST,
                               SDL_WINDOWEVENT_FOCUS_GAINED);
}

void restoreResumesPlay(test::TestContext& context) {
  checkActiveWindowResumesPlay(context, SDL_WINDOWEVENT_MINIMIZED,
                               SDL_WINDOWEVENT_RESTORED);
}

/**
 * @brief Checks that an inactive period does not lift a manual pause.
 */
void checkManualPauseSurvives(test::TestContext& context,
                              SDL_WindowEventID inactiveEvent,
                              SDL_WindowEventID activeEvent) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.press(SDL_SCANCODE_P);
  driver.frame();

  const int pausedWidth = driver.capture().hudWidth();

  driver.windowEvent(inactiveEvent);
  driver.frame(INACTIVE_TIME);
  driver.windowEvent(activeEvent);
  driver.frame(INACTIVE_TIME);
  driver.advance(50.0f, 1.0f);

  FL_CHECK_EQ(context, driver.capture().hudWidth(), pausedWidth);

  // Only P resumes the game.
  driver.press(SDL_SCANCODE_P);
  driver.advance(10.0f, 1.0f);

  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(FRAME + 10.0)), HUD_TOLERANCE);
}

void maximizeAfterMinimizeResumesPlay(test::TestContext& context) {
  // A window minimized while maximized may come back as maximized instead
  // of restored.
  checkActiveWindowResumesPlay(context, SDL_WINDOWEVENT_MINIMIZED,
                               SDL_WINDOWEVENT_MAXIMIZED);
}

void focusGainKeepsManualPause(test::TestContext& context) {
  checkManualPauseSurvives(context, SDL_WINDOWEVENT_FOCUS_LOST,
                           SDL_WINDOWEVENT_FOCUS_GAINED);
}

void restoreKeepsManualPause(test::TestContext& context) {
  checkManualPauseSurvives(context, SDL_WINDOWEVENT_MINIMIZED,
                           SDL_WINDOWEVENT_RESTORED);
}

void manualPauseWhileInactiveSurvivesResume(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_LOST);
  driver.frame();

  const int pausedWidth = driver.capture().hudWidth();

  // Pausing manually while the window is inactive keeps the game paused
  // after the window becomes active again.
  driver.press(SDL_SCANCODE_P);
  driver.frame();
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.advance(50.0f, 1.0f);

  FL_CHECK_EQ(context, driver.capture().hudWidth(), pausedWidth);
}

void autoPauseKeepsRestartConfirmationWorking(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.advance(100.0f, 1.0f);
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_LOST);
  driver.frame();

  // The confirmation opens and stays open across focus changes.
  driver.press(SDL_SCANCODE_R);
  driver.frame();
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.frame();
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_LOST);
  driver.frame();

  FL_CHECK_EQ(context, driver.title(), std::string(RESTART_TITLE));

  // Confirming restarts the room while the window is still inactive.
  driver.press(SDL_SCANCODE_RETURN);
  driver.frame();

  Frame frame = driver.capture();
  FL_CHECK_EQ(context, driver.title(), std::string(WINDOW_TITLE));
  FL_CHECK_EQ(context, frame.hudWidth(), HUD_FILL_WIDTH);
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);

  // The restart keeps the automatic pause until the window is active.
  driver.advance(50.0f, 1.0f);
  FL_CHECK_EQ(context, driver.capture().hudWidth(), HUD_FILL_WIDTH);

  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.frame();
  driver.advance(10.0f, 1.0f);

  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(10.0)), HUD_TOLERANCE);

  // Cancelling also works while the window is inactive.
  driver.windowEvent(SDL_WINDOWEVENT_MINIMIZED);
  driver.press(SDL_SCANCODE_R);
  driver.frame();
  FL_CHECK_EQ(context, driver.title(), std::string(RESTART_TITLE));

  driver.press(SDL_SCANCODE_ESCAPE);
  driver.frame();
  FL_CHECK_EQ(context, driver.title(), std::string(WINDOW_TITLE));
}

void repeatedWindowEventsAreSafe(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  // Both reasons, each reported twice, in one frame.
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_LOST);
  driver.windowEvent(SDL_WINDOWEVENT_MINIMIZED);
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_LOST);
  driver.windowEvent(SDL_WINDOWEVENT_MINIMIZED);
  driver.frame();

  const int pausedWidth = driver.capture().hudWidth();

  // Regaining the focus, even twice, does not resume a minimized window.
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.advance(50.0f, 1.0f);
  FL_CHECK_EQ(context, driver.capture().hudWidth(), pausedWidth);

  // A restore followed by a new minimize in the same frame stays paused.
  driver.windowEvent(SDL_WINDOWEVENT_RESTORED);
  driver.windowEvent(SDL_WINDOWEVENT_MINIMIZED);
  driver.advance(50.0f, 1.0f);
  FL_CHECK_EQ(context, driver.capture().hudWidth(), pausedWidth);

  // Restoring, even twice, resumes play.
  driver.windowEvent(SDL_WINDOWEVENT_RESTORED);
  driver.windowEvent(SDL_WINDOWEVENT_RESTORED);
  driver.frame(INACTIVE_TIME);
  FL_CHECK_EQ(context, driver.capture().hudWidth(), pausedWidth);

  driver.advance(10.0f, 1.0f);
  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(FRAME + 10.0)), HUD_TOLERANCE);

  // Repeated active events while active change nothing.
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.windowEvent(SDL_WINDOWEVENT_RESTORED);
  driver.frame();
  driver.advance(10.0f, 1.0f);
  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(2 * FRAME + 20.0)), HUD_TOLERANCE);
}

void briefInactivityDrainsNothing(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  const int activeWidth = driver.capture().hudWidth();

  // The window was inactive and active again between two frames: the long
  // frame that reports both events drains nothing.
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_LOST);
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.frame(INACTIVE_TIME);

  FL_CHECK_EQ(context, driver.capture().hudWidth(), activeWidth);

  driver.advance(10.0f, 1.0f);
  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(FRAME + 10.0)), HUD_TOLERANCE);
}

void resumeFrameIgnoresInteraction(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  // The window loses and regains the focus before E, all in one frame: the
  // switch must not toggle.
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_LOST);
  driver.windowEvent(SDL_WINDOWEVENT_FOCUS_GAINED);
  driver.press(SDL_SCANCODE_E);
  driver.frame();

  Frame frame = driver.capture();
  FL_CHECK_NOT_COLOR(context, isEmpty, switchLever(frame));
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(frame));
  FL_CHECK_COLOR(context, isRed, exitThreshold(frame));

  // E works again in the next active frame.
  driver.press(SDL_SCANCODE_E);
  driver.frame();

  frame = driver.capture();
  FL_CHECK_COLOR(context, isYellow, switchLever(frame));
  FL_CHECK_COLOR(context, isGreen, exitThreshold(frame));
}

/*
 * ---------------------------------------------------------------------------
 * Interactions.
 * ---------------------------------------------------------------------------
 */

void switchTogglesAndDrivesExit(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  Frame frame = driver.capture();
  FL_CHECK_COLOR(context, isYellow, switchLever(frame));
  FL_CHECK_COLOR(context, isGreen, exitThreshold(frame));

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  frame = driver.capture();
  FL_CHECK_NOT_COLOR(context, isEmpty, switchLever(frame));
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(frame));
  FL_CHECK_COLOR(context, isRed, exitThreshold(frame));
}

void lockedExitRejectsPlayer(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME);

  FL_CHECK_PLAYER_AT(context, driver.capture(), EXIT_POSITION);

  driver.press(SDL_SCANCODE_E);
  FL_CHECK(context, driver.frame());

  FL_CHECK(context, driver.printed(LOCKED_MESSAGE));
  FL_CHECK(context, !driver.printed(ESCAPED_MESSAGE));

  // The exit flashes briefly, then shows its locked color again.
  FL_CHECK_COLOR(context, isWhite, exitThreshold(driver.capture()));

  FL_CHECK(context, driver.advance(0.5f, FRAME));
  FL_CHECK_COLOR(context, isRed, exitThreshold(driver.capture()));
}

void unlockedExitEndsRoom(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  FL_CHECK(context, driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME));
  FL_CHECK_COLOR(context, isGreen, exitThreshold(driver.capture()));

  driver.press(SDL_SCANCODE_E);

  FL_CHECK(context, !driver.frame());
  FL_CHECK(context, driver.printed(ESCAPED_MESSAGE));
  FL_CHECK(context, !driver.printed(LOCKED_MESSAGE));
}

void crystalRechargesLanternOnce(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.advance(200.0f, 1.0f);
  driver.move({SDL_SCANCODE_A, SDL_SCANCODE_W}, CROSS_ROOM_TIME);

  const Frame before = driver.capture();

  FL_CHECK_PLAYER_AT(context, before, CRYSTAL_CORNER);
  FL_CHECK_COLOR(context, isBlue, crystal(before));

  const double energyBefore = energyAfter(FRAME + 200.0 + CROSS_ROOM_TIME);
  FL_CHECK_NEAR(context, before.hudWidth(), expectedHudWidth(energyBefore),
                HUD_TOLERANCE);

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  const Frame after = driver.capture();

  // The crystal recovers its fraction of the missing energy, disappears,
  // and the light grows at once.
  const double energyRecharged =
      energyBefore + CRYSTAL_RECOVERY * (100.0 - energyBefore);

  FL_CHECK_NEAR(context, after.hudWidth(), expectedHudWidth(energyRecharged),
                HUD_TOLERANCE);
  FL_CHECK_NOT_COLOR(context, isBlue, crystal(after));
  FL_CHECK(context, after.sceneBrightness(CRYSTAL_CORNER) >
                        before.sceneBrightness(CRYSTAL_CORNER));

  // A collected crystal cannot recharge the lantern again.
  driver.press(SDL_SCANCODE_E);
  driver.frame();

  FL_CHECK(context, driver.capture().hudWidth() <= after.hudWidth());
}

void rechargeLightsUpAtOnce(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.advance(200.0f, 1.0f);
  driver.move({SDL_SCANCODE_A, SDL_SCANCODE_W}, CROSS_ROOM_TIME);

  const Frame before = driver.capture();

  // Pausing in the same frame skips the update, so the light only grows
  // if the recharge itself updates it.
  driver.press(SDL_SCANCODE_E);
  driver.press(SDL_SCANCODE_P);
  driver.frame();

  const Frame after = driver.capture();

  FL_CHECK(context, after.hudWidth() > before.hudWidth());
  FL_CHECK(context, after.sceneBrightness(CRYSTAL_CORNER) >
                        before.sceneBrightness(CRYSTAL_CORNER));
}

/*
 * ---------------------------------------------------------------------------
 * Depletion.
 * ---------------------------------------------------------------------------
 */

void lanternDepletesDuringPlay(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  // Low energy: warning colors and indicator.
  driver.advance(495.0f, 5.0f);
  Frame frame = driver.capture();

  FL_CHECK(context, frame.hudWidth() > 0);
  FL_CHECK_COLOR(context, isRed, frame.hudBorder());
  FL_CHECK(context, frame.hudWarningShown());

  // Depleted: empty bar with a dim border, and it stays that way.
  FL_CHECK(context, driver.advance(5.0f, 1.0f));
  frame = driver.capture();

  FL_CHECK_EQ(context, frame.hudWidth(), 0);
  FL_CHECK_COLOR(context, isRed, frame.hudBorder());
  FL_CHECK(context, frame.hudBorder().r < 200);
  FL_CHECK(context, !frame.hudWarningShown());

  FL_CHECK(context, driver.advance(100.0f, 5.0f));
  FL_CHECK_EQ(context, driver.capture().hudWidth(), 0);
}

void playerStaysVisibleAndMovesWhenDepleted(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.advance(500.0f, 5.0f);

  Frame frame = driver.capture();
  FL_CHECK_EQ(context, frame.hudWidth(), 0);
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);

  const Vector2 moved{5.0f, 3.0f};
  FL_CHECK(context, driver.move({SDL_SCANCODE_D}, 0.4f));

  frame = driver.capture();
  FL_CHECK_PLAYER_AT(context, frame, moved);

  // The residual glow follows the player.
  FL_CHECK_COLOR(context, isWarmGlow, playerFeet(frame, moved));
  FL_CHECK_COLOR(context, isEmpty, playerFeet(frame, PLAYER_START));
}

void switchUsableWithEnoughLight(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  // At 10% energy, the switch still receives enough light to be used.
  driver.frame();
  driver.advance(450.0f, 5.0f);

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  FL_CHECK_COLOR(context, isYellow, switchLever(driver.capture()));
}

void switchVisibleButUnusableInDimLight(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  // At 5% energy, the switch is still visible but too dim to be used.
  driver.frame();
  driver.advance(475.0f, 5.0f);

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  const Frame frame = driver.capture();
  FL_CHECK_NOT_COLOR(context, isEmpty, switchLever(frame));
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(frame));

  // The switch did not activate, so the exit is still locked.
  FL_CHECK(context, driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME));
  driver.press(SDL_SCANCODE_E);

  FL_CHECK(context, driver.frame());
  FL_CHECK(context, driver.printed(LOCKED_MESSAGE));
}

void residualGlowGivesNoFunctionalLight(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.advance(495.0f, 5.0f);

  // No glow while the lantern still has energy.
  FL_CHECK_COLOR(context, isEmpty, playerFeet(driver.capture(), PLAYER_START));

  driver.advance(5.0f, 1.0f);

  Frame frame = driver.capture();
  FL_CHECK_EQ(context, frame.hudWidth(), 0);
  FL_CHECK_COLOR(context, isWarmGlow, playerFeet(frame, PLAYER_START));

  // The glow neither reveals nor enables the adjacent switch.
  FL_CHECK_COLOR(context, isEmpty, switchLever(frame));

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  FL_CHECK_COLOR(context, isEmpty, switchLever(driver.capture()));

  FL_CHECK(context, driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME));
  driver.press(SDL_SCANCODE_E);

  FL_CHECK(context, driver.frame());
  FL_CHECK(context, driver.printed(LOCKED_MESSAGE));
}

void unlockedExitWorksWhenDepleted(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  driver.advance(500.0f, 5.0f);
  FL_CHECK_EQ(context, driver.capture().hudWidth(), 0);

  // The exit needs no light to be used.
  FL_CHECK(context, driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME));
  driver.press(SDL_SCANCODE_E);

  FL_CHECK(context, !driver.frame());
  FL_CHECK(context, driver.printed(ESCAPED_MESSAGE));
}

/*
 * ---------------------------------------------------------------------------
 * Restart.
 * ---------------------------------------------------------------------------
 */

void restartRestoresRoom(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  const long initialBrightness = driver.capture().sceneBrightness(PLAYER_START);

  // Change everything that a restart restores.
  driver.press(SDL_SCANCODE_E);
  driver.frame();
  driver.move({SDL_SCANCODE_A, SDL_SCANCODE_W}, CROSS_ROOM_TIME);
  driver.press(SDL_SCANCODE_E);
  driver.frame();
  driver.advance(100.0f, 1.0f);

  Frame frame = driver.capture();
  FL_CHECK_NOT_COLOR(context, isBlue, crystal(frame));
  FL_CHECK(context, frame.hudWidth() < HUD_FILL_WIDTH);

  driver.press(SDL_SCANCODE_P);
  driver.frame();
  driver.press(SDL_SCANCODE_R);
  driver.frame();
  // The frame that confirms skips the update, however long it is, and
  // ignores the keys that follow the confirmation.
  driver.hold(SDL_SCANCODE_D);
  driver.press(SDL_SCANCODE_RETURN);
  driver.press(SDL_SCANCODE_E);
  driver.press(SDL_SCANCODE_P);
  driver.frame(10.0f);
  driver.release(SDL_SCANCODE_D);

  frame = driver.capture();

  FL_CHECK_EQ(context, driver.title(), std::string(WINDOW_TITLE));
  FL_CHECK_PLAYER_AT(context, frame, PLAYER_START);
  FL_CHECK_EQ(context, frame.hudWidth(), HUD_FILL_WIDTH);
  FL_CHECK_COLOR(context, isWhite, frame.hudBorder());
  FL_CHECK_NOT_COLOR(context, isEmpty, switchLever(frame));
  FL_CHECK_NOT_COLOR(context, isYellow, switchLever(frame));
  FL_CHECK_COLOR(context, isRed, exitThreshold(frame));
  FL_CHECK_COLOR(context, isBlue, crystal(frame));

  // The light matches a full lantern at the start again.
  FL_CHECK_NEAR(context, frame.sceneBrightness(PLAYER_START), initialBrightness,
                initialBrightness * 0.01);

  // The restart cleared the pause, and the P pressed after the
  // confirmation was ignored: energy drains again.
  driver.advance(10.0f, 1.0f);

  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyAfter(10.0)), HUD_TOLERANCE);
}

void restartClearsLockedExitFeedback(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();
  driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME);

  driver.press(SDL_SCANCODE_E);
  driver.frame();
  FL_CHECK_COLOR(context, isWhite, exitThreshold(driver.capture()));

  // Restart while the exit is still flashing.
  driver.press(SDL_SCANCODE_R);
  driver.frame();
  driver.press(SDL_SCANCODE_RETURN);
  driver.frame();

  FL_CHECK_PLAYER_AT(context, driver.capture(), PLAYER_START);
  FL_CHECK_COLOR(context, isRed, exitThreshold(driver.capture()));

  driver.frame();
  FL_CHECK_COLOR(context, isRed, exitThreshold(driver.capture()));
}

void restartedObjectsWorkAgain(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  // Activate the switch and collect the crystal, then restart.
  driver.press(SDL_SCANCODE_E);
  driver.frame();
  driver.move({SDL_SCANCODE_A, SDL_SCANCODE_W}, CROSS_ROOM_TIME);
  driver.press(SDL_SCANCODE_E);
  driver.frame();

  driver.press(SDL_SCANCODE_R);
  driver.frame();
  driver.press(SDL_SCANCODE_RETURN);
  driver.frame();

  // The switch was reset, so the exit is locked again.
  driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME);
  driver.press(SDL_SCANCODE_E);

  FL_CHECK(context, driver.frame());
  FL_CHECK(context, driver.printed(LOCKED_MESSAGE));

  // The crystal is available again and recharges the lantern.
  driver.advance(100.0f, 1.0f);
  driver.move({SDL_SCANCODE_A, SDL_SCANCODE_W}, CROSS_ROOM_TIME);

  const int before = driver.capture().hudWidth();
  // Active time since the restart: walk to the exit, try it, wait and
  // walk to the crystal.
  const double energyBefore =
      energyAfter(CROSS_ROOM_TIME + FRAME + 100.0 + CROSS_ROOM_TIME);

  FL_CHECK_NEAR(context, before, expectedHudWidth(energyBefore), HUD_TOLERANCE);

  driver.press(SDL_SCANCODE_E);
  driver.frame();

  FL_CHECK_NEAR(context, driver.capture().hudWidth(),
                expectedHudWidth(energyBefore +
                                 CRYSTAL_RECOVERY * (100.0 - energyBefore)),
                HUD_TOLERANCE);
}

/*
 * ---------------------------------------------------------------------------
 * Complete room.
 * ---------------------------------------------------------------------------
 */

void completeRoom(test::TestContext& context) {
  GameDriver driver;
  FL_REQUIRE_START(context, driver);

  driver.frame();

  // Play for a while: the lantern drains.
  FL_CHECK(context, driver.advance(200.0f, 1.0f));

  // Collect the crystal: the lantern recharges.
  FL_CHECK(context,
           driver.move({SDL_SCANCODE_A, SDL_SCANCODE_W}, CROSS_ROOM_TIME));

  const int drained = driver.capture().hudWidth();

  driver.press(SDL_SCANCODE_E);
  FL_CHECK(context, driver.frame());

  const int recharged = driver.capture().hudWidth();
  FL_CHECK(context, recharged > drained);

  // Walk back to the switch and activate it: the exit unlocks.
  FL_CHECK(context, driver.move({SDL_SCANCODE_D}, 1.0f));
  FL_CHECK(context, driver.move({SDL_SCANCODE_S}, 1.0f));

  FL_CHECK_PLAYER_AT(context, driver.capture(), SWITCH_POSITION);

  driver.press(SDL_SCANCODE_E);
  FL_CHECK(context, driver.frame());

  // Walk to the exit and leave the room.
  FL_CHECK(context, driver.move({SDL_SCANCODE_D}, CROSS_ROOM_TIME));
  FL_CHECK_COLOR(context, isGreen, exitThreshold(driver.capture()));

  driver.press(SDL_SCANCODE_E);

  FL_CHECK(context, !driver.frame());
  FL_CHECK(context, driver.printed(ESCAPED_MESSAGE));
  FL_CHECK(context, !driver.printed(LOCKED_MESSAGE));
}

/*
 * ---------------------------------------------------------------------------
 * SDL resources.
 * ---------------------------------------------------------------------------
 */

void sdlIsReleasedAfterEachGame(test::TestContext& context) {
  {
    GameDriver driver;
    FL_REQUIRE_START(context, driver);
    driver.frame();
    FL_CHECK(context, SDL_WasInit(SDL_INIT_VIDEO) != 0);
  }

  FL_CHECK_EQ(context, SDL_WasInit(SDL_INIT_EVERYTHING), Uint32{0});

  // A failing case that throws still releases SDL.
  try {
    GameDriver driver;
    FL_REQUIRE_START(context, driver);
    driver.frame();
    throw std::runtime_error("simulated failure");
  } catch (const std::runtime_error&) {}

  FL_CHECK_EQ(context, SDL_WasInit(SDL_INIT_EVERYTHING), Uint32{0});

  // A new game starts cleanly afterwards.
  GameDriver driver;
  FL_REQUIRE_START(context, driver);
  FL_CHECK(context, driver.frame());
  FL_CHECK_EQ(context, driver.capture().hudWidth(), HUD_FILL_WIDTH);
}

} // namespace

int main(int argc, char** argv) {
  return test::runTests(
      "GameIntegration",
      {
          {"initialRoomState", initialRoomState},
          {"lightingFollowsLanternEnergy", lightingFollowsLanternEnergy},
          {"energyDrainsDuringPlay", energyDrainsDuringPlay},
          {"pauseStopsDrainMovementAndInteraction",
           pauseStopsDrainMovementAndInteraction},
          {"restartConfirmationStopsDrain", restartConfirmationStopsDrain},
          {"cancelledRestartKeepsPause", cancelledRestartKeepsPause},
          {"windowCloseEndsGame", windowCloseEndsGame},
          {"focusLossStopsPlay", focusLossStopsPlay},
          {"minimizeStopsPlay", minimizeStopsPlay},
          {"focusGainResumesPlay", focusGainResumesPlay},
          {"restoreResumesPlay", restoreResumesPlay},
          {"maximizeAfterMinimizeResumesPlay",
           maximizeAfterMinimizeResumesPlay},
          {"focusGainKeepsManualPause", focusGainKeepsManualPause},
          {"restoreKeepsManualPause", restoreKeepsManualPause},
          {"manualPauseWhileInactiveSurvivesResume",
           manualPauseWhileInactiveSurvivesResume},
          {"autoPauseKeepsRestartConfirmationWorking",
           autoPauseKeepsRestartConfirmationWorking},
          {"repeatedWindowEventsAreSafe", repeatedWindowEventsAreSafe},
          {"briefInactivityDrainsNothing", briefInactivityDrainsNothing},
          {"resumeFrameIgnoresInteraction", resumeFrameIgnoresInteraction},
          {"switchTogglesAndDrivesExit", switchTogglesAndDrivesExit},
          {"lockedExitRejectsPlayer", lockedExitRejectsPlayer},
          {"unlockedExitEndsRoom", unlockedExitEndsRoom},
          {"crystalRechargesLanternOnce", crystalRechargesLanternOnce},
          {"rechargeLightsUpAtOnce", rechargeLightsUpAtOnce},
          {"lanternDepletesDuringPlay", lanternDepletesDuringPlay},
          {"playerStaysVisibleAndMovesWhenDepleted",
           playerStaysVisibleAndMovesWhenDepleted},
          {"switchUsableWithEnoughLight", switchUsableWithEnoughLight},
          {"switchVisibleButUnusableInDimLight",
           switchVisibleButUnusableInDimLight},
          {"residualGlowGivesNoFunctionalLight",
           residualGlowGivesNoFunctionalLight},
          {"unlockedExitWorksWhenDepleted", unlockedExitWorksWhenDepleted},
          {"restartRestoresRoom", restartRestoresRoom},
          {"restartClearsLockedExitFeedback", restartClearsLockedExitFeedback},
          {"restartedObjectsWorkAgain", restartedObjectsWorkAgain},
          {"completeRoom", completeRoom},
          {"sdlIsReleasedAfterEachGame", sdlIsReleasedAfterEachGame},
      },
      argc, argv);
}
