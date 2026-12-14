#include "Game.h"

#include "Log.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <utility>

Game::Game(KeyboardStateSource keyboardStateSource)
    : playerPosition{PLAYER_START_X, PLAYER_START_Y}, running(false),
      window(nullptr), renderer(nullptr), deltaTime(0.0f),
      keyboardStateSource(keyboardStateSource) {
  /*
   * The interaction system takes ownership of the room objects. Game
   * keeps non-owning pointers to read and coordinate their states.
   */
  auto switchObject = std::make_unique<Switch>(Vector2{SWITCH_X, SWITCH_Y});
  roomSwitch = switchObject.get();
  interactionSystem.addObject(std::move(switchObject));

  auto exitObject =
      std::make_unique<Exit>(Vector2{EXIT_OBJECT_X, EXIT_OBJECT_Y});
  roomExit = exitObject.get();
  interactionSystem.addObject(std::move(exitObject));

  auto crystalObject = std::make_unique<RechargeCrystal>(
      Vector2{CRYSTAL_X, CRYSTAL_Y}, CrystalType::Blue);
  crystals.push_back(crystalObject.get());
  interactionSystem.addObject(std::move(crystalObject));
}

Game::~Game() {
  lightingSystem.shutdown();

  if (renderer != nullptr) { SDL_DestroyRenderer(renderer); }

  if (window != nullptr) { SDL_DestroyWindow(window); }

  SDL_Quit();
}

bool Game::initialize() {
  /*
   * Initialize only the SDL subsystem currently required by
   * Fairy Lights.
   */
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::cerr << "Failed to initialize SDL: " << SDL_GetError() << std::endl;

    return false;
  }

  /*
   * Create the main application window.
   */
  window = SDL_CreateWindow(WINDOW_TITLE, SDL_WINDOWPOS_CENTERED,
                            SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_SHOWN);

  if (window == nullptr) {
    std::cerr << "Failed to create SDL window: " << SDL_GetError() << std::endl;

    SDL_Quit();

    return false;
  }

  /*
   * Create the renderer used by the game.
   */
  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

  if (renderer == nullptr) {
    std::cerr << "Failed to create SDL renderer: " << SDL_GetError()
              << std::endl;

    SDL_DestroyWindow(window);
    window = nullptr;

    SDL_Quit();

    return false;
  }

  if (!lightingSystem.initialize(renderer, 800, 600)) {
    std::cerr << "Failed to initialize lighting system." << std::endl;

    SDL_DestroyRenderer(renderer);
    renderer = nullptr;

    SDL_DestroyWindow(window);
    window = nullptr;

    SDL_Quit();

    return false;
  }

  /*
   * Place the light before the first frame so early lighting queries do
   * not use the default light position.
   */
  updateLighting();

  running = true;

  FL_LOG_DEBUG("Game", "Initialized: window 800x600, energy "
                           << lantern.getCurrentEnergy() << "/"
                           << lantern.getMaxEnergy() << ".");

  return true;
}

int Game::run() {
  if (!initialize()) { return 1; }

  Uint64 previousTime = SDL_GetPerformanceCounter();

  while (running) {
    const Uint64 currentTime = SDL_GetPerformanceCounter();

    const float frameTime = static_cast<float>(currentTime - previousTime) /
                            static_cast<float>(SDL_GetPerformanceFrequency());

    previousTime = currentTime;

    /*
     * The frame time is still measured every frame while paused or while
     * the restart confirmation is open, so the first frame after resuming
     * only covers that frame, not the whole wait. The frame that lifts an
     * automatic pause is not drained at all (see processEvents()).
     */
    runFrame(frameTime);
  }

  return 0;
}

bool Game::runFrame(float deltaTime) {
  this->deltaTime = deltaTime;

  const bool skipUpdate = processEvents();

  /*
   * The frame that confirms or cancels a restart skips update() too, so
   * a restart is never followed by drain or movement in the same frame
   * and a cancel never changes gameplay. So does any frame in which the
   * automatic pause was active, including the one that lifts it.
   */
  if (!manuallyPaused && !isAutoPaused() && !restartConfirmationOpen &&
      !skipUpdate) {
    update();
  }

  render();

  return running;
}

bool Game::processEvents() {
  bool restartConfirmationResolved = false;

  /*
   * After an inactive period, the window events that end it may arrive in
   * the same call as those that started it, and the frame time may then
   * include the whole inactive period. Any frame that saw the automatic
   * pause skips its update, so that time is never drained.
   */
  bool autoPauseSeen = isAutoPaused();

  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      FL_LOG_DEBUG("Game", "Window close requested.");
      running = false;
    }

    if (event.type == SDL_WINDOWEVENT) {
      handleWindowEvent(event.window);
      autoPauseSeen = autoPauseSeen || isAutoPaused();
    }

    /*
     * Pause, interaction and restart are single-press actions: held keys
     * generate repeated SDL_KEYDOWN events with a non-zero repeat flag,
     * which are ignored.
     *
     * Once a restart confirmation is confirmed or cancelled, the remaining
     * key events of this frame are ignored, so they cannot pause, interact
     * or reopen the confirmation right after it. SDL_QUIT is still handled.
     */
    if (!restartConfirmationResolved && event.type == SDL_KEYDOWN &&
        event.key.repeat == 0) {
      const SDL_Scancode key = event.key.keysym.scancode;

      /*
       * While the restart confirmation is open, only Enter and Esc are
       * handled. Restarting always leaves the game unpaused; cancelling
       * keeps the previous pause state.
       */
      if (restartConfirmationOpen) {
        if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER) {
          FL_LOG_DEBUG("Game", "Room restart confirmed.");
          restartRoom();
          setRestartConfirmationOpen(false);
          restartConfirmationResolved = true;
        } else if (key == SDL_SCANCODE_ESCAPE) {
          FL_LOG_DEBUG("Game", "Room restart cancelled.");
          setRestartConfirmationOpen(false);
          restartConfirmationResolved = true;
        }
      } else {
        if (key == SDL_SCANCODE_R) {
          FL_LOG_DEBUG("Game", "Room restart requested.");
          setRestartConfirmationOpen(true);
        }

        if (key == SDL_SCANCODE_P) {
          manuallyPaused = !manuallyPaused;
          FL_LOG_DEBUG("Game", (manuallyPaused ? "Paused." : "Resumed."));
        }

        /*
         * A frame that saw the automatic pause ignores interaction, even
         * after the window became active again earlier in this frame.
         */
        if (!manuallyPaused && !autoPauseSeen && key == SDL_SCANCODE_E) {
          FL_LOG_DEBUG("Game", "Interaction requested at ("
                                   << playerPosition.x << ", "
                                   << playerPosition.y << ").");

          /*
           * Crystals only accept interaction while the lantern is missing
           * energy, so a full lantern never consumes one and never lets
           * it block another object.
           */
          const bool rechargeNeeded =
              lantern.getCurrentEnergy() < lantern.getMaxEnergy();

          for (RechargeCrystal* crystal : crystals) {
            crystal->setRechargeNeeded(rechargeNeeded);
          }

          interactionSystem.tryInteract(
              playerPosition, [this](const Vector2& worldPosition) {
                return getLightIntensityAt(worldPosition);
              });

          collectCrystals();
        }
      }
    }
  }

  return restartConfirmationResolved || autoPauseSeen;
}

void Game::handleWindowEvent(const SDL_WindowEvent& event) {
  const bool wasAutoPaused = isAutoPaused();

  switch (event.event) {
  case SDL_WINDOWEVENT_FOCUS_LOST:
    windowFocusLost = true;
    break;
  case SDL_WINDOWEVENT_FOCUS_GAINED:
    windowFocusLost = false;
    break;
  case SDL_WINDOWEVENT_MINIMIZED:
    windowMinimized = true;
    break;
  /*
   * A minimized window that was maximized before may come back as
   * maximized instead of restored.
   */
  case SDL_WINDOWEVENT_RESTORED:
  case SDL_WINDOWEVENT_MAXIMIZED:
    windowMinimized = false;
    break;
  default:
    return;
  }

  /*
   * Only actual transitions are logged, so repeated window events log
   * nothing.
   */
  if (isAutoPaused() != wasAutoPaused) {
    FL_LOG_DEBUG("Game",
                 (isAutoPaused() ? "Auto-paused: window inactive."
                                 : "Auto-pause lifted: window active again."));
  }
}

bool Game::isAutoPaused() const {
  return windowFocusLost || windowMinimized;
}

void Game::update() {
  /*
   * The lantern drains every active frame, whether or not the player
   * moves.
   */
  lantern.update(deltaTime);

  updatePlayer();
  updateLighting();
  updateMechanisms();
  checkExit();
}

void Game::updatePlayer() {
  const Uint8* keyboardState = keyboardStateSource(nullptr);

  constexpr float PLAYER_SPEED = 2.5f;

  Vector2 movement{0.0f, 0.0f};

  if (keyboardState[SDL_SCANCODE_W]) { movement.y -= 1.0f; }
  if (keyboardState[SDL_SCANCODE_S]) { movement.y += 1.0f; }
  if (keyboardState[SDL_SCANCODE_A]) { movement.x -= 1.0f; }
  if (keyboardState[SDL_SCANCODE_D]) { movement.x += 1.0f; }

  /*
   * Normalize the movement vector so diagonal movement
   * does not become faster than horizontal or vertical movement.
   */
  const float magnitude =
      std::sqrt(movement.x * movement.x + movement.y * movement.y);

  if (magnitude > 0.0f) {
    movement.x /= magnitude;
    movement.y /= magnitude;
  }

  playerPosition.x += movement.x * PLAYER_SPEED * deltaTime;
  playerPosition.y += movement.y * PLAYER_SPEED * deltaTime;

  /*
   * Keep the player inside the playable area of the room.
   */
  if (playerPosition.x < PLAYER_MIN_X) { playerPosition.x = PLAYER_MIN_X; }

  if (playerPosition.x > PLAYER_MAX_X) { playerPosition.x = PLAYER_MAX_X; }

  if (playerPosition.y < PLAYER_MIN_Y) { playerPosition.y = PLAYER_MIN_Y; }

  if (playerPosition.y > PLAYER_MAX_Y) { playerPosition.y = PLAYER_MAX_Y; }
}

void Game::updateLighting() {
  /*
   * The lantern is held slightly above the player's feet, and its light
   * dims with its remaining energy.
   */
  constexpr float LANTERN_HEIGHT = 12.0f;

  const Vector2 lightPosition =
      worldToScreen(playerPosition.x, playerPosition.y);

  lightingSystem.update(lightPosition.x, lightPosition.y - LANTERN_HEIGHT,
                        lantern.getIntensity());
}

float Game::getLightIntensityAt(const Vector2& worldPosition) const {
  return lightingSystem.getLightIntensity(
      worldToScreen(worldPosition.x, worldPosition.y));
}

bool Game::isVisible(const InteractiveObject& object) const {
  return getLightIntensityAt(object.getPosition()) >=
         object.getMinVisibleIntensity();
}

void Game::updateMechanisms() {
  if (roomSwitch == nullptr || roomExit == nullptr) { return; }

  roomExit->setUnlocked(roomSwitch->getState() == SwitchState::Active);
}

void Game::checkExit() {
  if (roomExit == nullptr) { return; }

  if (lockedFeedbackTimer > 0.0f) {
    lockedFeedbackTimer = std::max(0.0f, lockedFeedbackTimer - deltaTime);
  }

  if (roomExit->consumeLockedAttempt()) {
    std::cout << "The exit is locked." << std::endl;

    lockedFeedbackTimer = LOCKED_FEEDBACK_DURATION;
  }

  if (roomExit->hasEscaped()) {
    std::cout << "You escaped the room!" << std::endl;

    FL_LOG_DEBUG("Game", "Player escaped. Ending game loop.");

    running = false;
  }
}

void Game::collectCrystals() {
  bool recharged = false;

  for (RechargeCrystal* crystal : crystals) {
    if (crystal->consumeCollection()) {
      lantern.recharge(crystal->getRecoveryFraction());
      recharged = true;
    }
  }

  if (recharged) { updateLighting(); }
}

void Game::restartRoom() {
  playerPosition = Vector2{PLAYER_START_X, PLAYER_START_Y};

  lantern.reset();

  if (roomSwitch != nullptr) { roomSwitch->reset(); }

  if (roomExit != nullptr) { roomExit->reset(); }

  for (RechargeCrystal* crystal : crystals) { crystal->reset(); }

  lockedFeedbackTimer = 0.0f;

  /*
   * The restart clears only the manual pause. The automatic pause follows
   * the window state, which a restart does not change.
   */
  manuallyPaused = false;

  /*
   * Move the light right away, so the next rendered frame and any
   * lighting query already use the initial position.
   */
  updateLighting();

  FL_LOG_DEBUG("Game", "Room restarted: player ("
                           << playerPosition.x << ", " << playerPosition.y
                           << "), energy " << lantern.getCurrentEnergy()
                           << ".");
}

void Game::setRestartConfirmationOpen(bool open) {
  restartConfirmationOpen = open;

  if (window != nullptr) {
    SDL_SetWindowTitle(window,
                       open ? RESTART_CONFIRMATION_TITLE : WINDOW_TITLE);
  }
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
  for (int y = 0; y < ROOM_HEIGHT; ++y) {
    for (int x = 0; x < ROOM_WIDTH; ++x) { drawIsometricTile(x, y); }
  }

  /*
   * Environment objects are part of the world, so they are drawn
   * before the darkness overlay is applied. Each one draws itself only
   * while it receives enough light to be visible.
   */
  drawSwitch();
  drawExit();

  /*
   * Apply the darkness overlay over the rendered world.
   */
  lightingSystem.render();

  /*
   * With a depleted lantern, a residual glow marks the floor beneath the
   * player. It is drawn above the overlay and below the player.
   */
  drawResidualGlow();

  /*
   * Crystals are drawn above the overlay so they stay recognizable in
   * the dark, including when the lantern is depleted.
   */
  drawCrystals();

  /*
   * Draw the player above the lighting overlay.
   */
  drawPlayer();

  /*
   * The HUD is drawn last, so it is always visible above the scene.
   */
  drawHud();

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
  const bool isBoundary =
      x == 0 || x == ROOM_WIDTH - 1 || y == 0 || y == ROOM_HEIGHT - 1;

  /*
   * The exit wall tile is part of the exit representation, so it only
   * shows the exit while the exit is visible; otherwise it is a wall.
   */
  const bool isExit =
      x == EXIT_X && y == EXIT_Y && roomExit != nullptr && isVisible(*roomExit);

  const Vector2 center =
      worldToScreen(static_cast<float>(x), static_cast<float>(y));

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
      {static_cast<int>(center.x),
       static_cast<int>(center.y + TILE_HEIGHT / 2)},
      {static_cast<int>(center.x - TILE_WIDTH / 2), static_cast<int>(center.y)},
      {static_cast<int>(center.x),
       static_cast<int>(center.y - TILE_HEIGHT / 2)}};

  if (isExit) {
    /*
     * The exit wall tile uses the same color as the exit threshold,
     * so the door shows whether it is locked or unlocked.
     */
    const SDL_Color exitColor = getExitColor();

    SDL_SetRenderDrawColor(renderer, exitColor.r, exitColor.g, exitColor.b,
                           exitColor.a);
  } else if (isBoundary) {
    /*
     * Boundary tiles represent the walls of the room.
     */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
  } else {
    /*
     * Interior tiles represent the floor.
     */
    SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
  }

  SDL_RenderDrawLines(renderer, points, 5);

  if (isBoundary) {
    /*
     * Create the lower vertices of the wall by extending
     * the left and right sides vertically.
     */
    const SDL_Point wallPoints[] = {{points[1].x, points[1].y + WALL_HEIGHT},
                                    {points[2].x, points[2].y + WALL_HEIGHT},
                                    {points[3].x, points[3].y + WALL_HEIGHT},
                                    {points[0].x, points[0].y + WALL_HEIGHT},
                                    {points[1].x, points[1].y + WALL_HEIGHT}};

    SDL_RenderDrawLines(renderer, wallPoints, 5);

    /*
     * Connect the upper and lower vertices to create
     * the visible vertical faces.
     */
    SDL_RenderDrawLine(renderer, points[1].x, points[1].y, wallPoints[0].x,
                       wallPoints[0].y);

    SDL_RenderDrawLine(renderer, points[2].x, points[2].y, wallPoints[1].x,
                       wallPoints[1].y);

    SDL_RenderDrawLine(renderer, points[3].x, points[3].y, wallPoints[2].x,
                       wallPoints[2].y);

    SDL_RenderDrawLine(renderer, points[0].x, points[0].y, wallPoints[3].x,
                       wallPoints[3].y);
  }
}

void Game::drawPlayer() {
  const Vector2 screenPosition =
      worldToScreen(playerPosition.x, playerPosition.y);

  /*
   * The player is currently represented by a simple
   * rectangle. This is only a temporary visual representation.
   */
  const int playerWidth = 16;
  const int playerHeight = 24;

  SDL_Rect playerRect{static_cast<int>(screenPosition.x - playerWidth / 2),
                      static_cast<int>(screenPosition.y - playerHeight),

                      playerWidth, playerHeight};

  SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
  SDL_RenderFillRect(renderer, &playerRect);
}

void Game::drawSwitch() {
  if (roomSwitch == nullptr || !isVisible(*roomSwitch)) { return; }

  const Vector2 position = roomSwitch->getPosition();
  const Vector2 screenPosition = worldToScreen(position.x, position.y);

  const bool isActive = roomSwitch->getState() == SwitchState::Active;

  const int baseX = static_cast<int>(screenPosition.x);
  const int baseY = static_cast<int>(screenPosition.y);

  /*
   * The switch is represented by a small diamond base on the floor
   * and a lever-like block standing on it. Both use a dim color while
   * inactive and a bright warm color while active.
   */
  constexpr int BASE_HALF_WIDTH = 10;
  constexpr int BASE_HALF_HEIGHT = 5;
  constexpr int LEVER_WIDTH = 8;
  constexpr int LEVER_HEIGHT = 14;

  if (isActive) {
    SDL_SetRenderDrawColor(renderer, 255, 220, 80, 255);
  } else {
    SDL_SetRenderDrawColor(renderer, 70, 70, 90, 255);
  }

  const SDL_Point basePoints[] = {{baseX, baseY - BASE_HALF_HEIGHT},
                                  {baseX + BASE_HALF_WIDTH, baseY},
                                  {baseX, baseY + BASE_HALF_HEIGHT},
                                  {baseX - BASE_HALF_WIDTH, baseY},
                                  {baseX, baseY - BASE_HALF_HEIGHT}};

  SDL_RenderDrawLines(renderer, basePoints, 5);

  const SDL_Rect leverRect{baseX - LEVER_WIDTH / 2, baseY - LEVER_HEIGHT,
                           LEVER_WIDTH, LEVER_HEIGHT};

  SDL_RenderFillRect(renderer, &leverRect);

  /*
   * A light outline keeps the inactive switch readable against the
   * dark floor and darkness overlay.
   */
  SDL_SetRenderDrawColor(renderer, 160, 160, 180, 255);
  SDL_RenderDrawRect(renderer, &leverRect);
}

SDL_Color Game::getExitColor() const {
  if (roomExit == nullptr || roomExit->getState() == ExitState::Locked) {
    /*
     * A locked exit flashes white briefly after a failed attempt.
     */
    if (lockedFeedbackTimer > 0.0f) { return SDL_Color{255, 255, 255, 255}; }

    return SDL_Color{200, 50, 50, 255};
  }

  return SDL_Color{80, 230, 120, 255};
}

void Game::drawExit() {
  if (roomExit == nullptr || !isVisible(*roomExit)) { return; }

  const Vector2 position = roomExit->getPosition();
  const Vector2 screenPosition = worldToScreen(position.x, position.y);

  const int centerX = static_cast<int>(screenPosition.x);
  const int centerY = static_cast<int>(screenPosition.y);

  /*
   * The exit threshold is a diamond on the floor in front of the exit
   * wall tile. While locked, it is crossed by two bars.
   */
  constexpr int HALF_WIDTH = 20;
  constexpr int HALF_HEIGHT = 10;

  const SDL_Color color = getExitColor();

  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

  const SDL_Point points[] = {{centerX, centerY - HALF_HEIGHT},
                              {centerX + HALF_WIDTH, centerY},
                              {centerX, centerY + HALF_HEIGHT},
                              {centerX - HALF_WIDTH, centerY},
                              {centerX, centerY - HALF_HEIGHT}};

  SDL_RenderDrawLines(renderer, points, 5);

  if (roomExit->getState() == ExitState::Locked) {
    SDL_RenderDrawLine(renderer, points[0].x, points[0].y, points[2].x,
                       points[2].y);
    SDL_RenderDrawLine(renderer, points[1].x, points[1].y, points[3].x,
                       points[3].y);
  }
}

void Game::drawCrystals() {
  /*
   * Each crystal is represented by a filled upright diamond standing on
   * its floor position, centered in its halo.
   */
  constexpr int HALF_WIDTH = 6;
  constexpr int HALF_HEIGHT = 10;

  /*
   * Drawing coordinates are relative to the viewport, so the visible area
   * starts at the origin and has the viewport's size.
   */
  SDL_Rect viewport{0, 0, 0, 0};
  SDL_RenderGetViewport(renderer, &viewport);
  const SDL_Rect visibleArea{0, 0, viewport.w, viewport.h};

  for (const RechargeCrystal* crystal : crystals) {
    if (!crystal->isAvailable()) { continue; }

    const Vector2 position = crystal->getPosition();
    const Vector2 screenPosition = worldToScreen(position.x, position.y);

    const int centerX = static_cast<int>(screenPosition.x);
    const int centerY = static_cast<int>(screenPosition.y) - HALF_HEIGHT;

    /*
     * The halo is the largest part of a crystal: the crystal is skipped
     * only when the halo lies entirely outside the visible area.
     */
    const SDL_Rect haloBounds{
        centerX - CRYSTAL_HALO_RADIUS, centerY - CRYSTAL_HALO_RADIUS,
        2 * CRYSTAL_HALO_RADIUS + 1, 2 * CRYSTAL_HALO_RADIUS + 1};

    if (!SDL_HasIntersection(&haloBounds, &visibleArea)) { continue; }

    /*
     * Brightness follows the functional light received at the crystal's
     * position, which accounts for the lantern's energy, distance and
     * falloff. It never drops below a minimum self-emission.
     */
    const float received =
        std::clamp(getLightIntensityAt(position), 0.0f, 1.0f);

    const float brightness =
        CRYSTAL_MIN_BRIGHTNESS + (1.0f - CRYSTAL_MIN_BRIGHTNESS) * received;

    const Uint8 haloAlpha = static_cast<Uint8>(std::lround(
        CRYSTAL_HALO_MIN_ALPHA +
        (CRYSTAL_HALO_MAX_ALPHA - CRYSTAL_HALO_MIN_ALPHA) * received));

    const SDL_Color color = getCrystalColor(crystal->getType());

    drawRadialGlow(centerX, centerY, CRYSTAL_HALO_RADIUS, CRYSTAL_HALO_RADIUS,
                   color, haloAlpha);

    SDL_SetRenderDrawColor(
        renderer, static_cast<Uint8>(std::lround(color.r * brightness)),
        static_cast<Uint8>(std::lround(color.g * brightness)),
        static_cast<Uint8>(std::lround(color.b * brightness)), color.a);

    for (int dy = -HALF_HEIGHT; dy <= HALF_HEIGHT; ++dy) {
      const int halfRow =
          HALF_WIDTH * (HALF_HEIGHT - std::abs(dy)) / HALF_HEIGHT;

      SDL_RenderDrawLine(renderer, centerX - halfRow, centerY + dy,
                         centerX + halfRow, centerY + dy);
    }
  }
}

void Game::drawRadialGlow(int centerX, int centerY, int radiusX, int radiusY,
                          SDL_Color color, Uint8 alpha) {
  constexpr float TWO_PI = 6.28318530718f;

  /*
   * A fan of triangles around the center. SDL interpolates color and
   * alpha between the opaque center and the transparent edge.
   */
  std::array<SDL_Vertex, RADIAL_GLOW_SEGMENTS + 1> vertices{};
  std::array<int, RADIAL_GLOW_SEGMENTS * 3> indices{};

  vertices[0].position = {static_cast<float>(centerX),
                          static_cast<float>(centerY)};
  vertices[0].color = {color.r, color.g, color.b, alpha};

  for (int i = 0; i < RADIAL_GLOW_SEGMENTS; ++i) {
    const float angle = TWO_PI * static_cast<float>(i) / RADIAL_GLOW_SEGMENTS;

    SDL_Vertex& edge = vertices[static_cast<std::size_t>(i) + 1];
    edge.position = {centerX + radiusX * std::cos(angle),
                     centerY + radiusY * std::sin(angle)};
    edge.color = {color.r, color.g, color.b, 0};

    const std::size_t triangle = static_cast<std::size_t>(i) * 3;
    indices[triangle] = 0;
    indices[triangle + 1] = i + 1;
    indices[triangle + 2] = (i + 1) % RADIAL_GLOW_SEGMENTS + 1;
  }

  /*
   * The blend mode is only changed if it can be restored. Failures only
   * lose the glow for this frame; they are not logged, since they would
   * repeat every frame.
   */
  SDL_BlendMode previousBlendMode = SDL_BLENDMODE_NONE;

  if (SDL_GetRenderDrawBlendMode(renderer, &previousBlendMode) != 0) { return; }

  if (SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) != 0) {
    return;
  }

  SDL_RenderGeometry(renderer, nullptr, vertices.data(),
                     static_cast<int>(vertices.size()), indices.data(),
                     static_cast<int>(indices.size()));

  SDL_SetRenderDrawBlendMode(renderer, previousBlendMode);
}

void Game::drawResidualGlow() {
  if (!lantern.isDepleted()) { return; }

  /*
   * The player stands on its world position, so the glow is centered on
   * that floor point, beneath the player's feet.
   */
  const Vector2 screenPosition =
      worldToScreen(playerPosition.x, playerPosition.y);

  drawRadialGlow(static_cast<int>(screenPosition.x),
                 static_cast<int>(screenPosition.y), RESIDUAL_GLOW_RADIUS_X,
                 RESIDUAL_GLOW_RADIUS_Y, RESIDUAL_GLOW_COLOR,
                 RESIDUAL_GLOW_ALPHA);
}

void Game::drawHud() {
  /*
   * The bar has a one-pixel border and a one-pixel gap around the fill.
   */
  constexpr int INNER_X = HUD_X + 2;
  constexpr int INNER_Y = HUD_Y + 2;
  constexpr int INNER_WIDTH = HUD_WIDTH - 4;
  constexpr int INNER_HEIGHT = HUD_HEIGHT - 4;

  /*
   * The threshold mark extends past the bar, so it stays visible over
   * any fill color.
   */
  constexpr int MARK_OVERHANG = 3;

  /*
   * The "!" indicator sits to the right of the bar, as tall as the bar:
   * a stem, a gap and a dot.
   */
  constexpr int INDICATOR_X = HUD_X + HUD_WIDTH + 8;
  constexpr int INDICATOR_WIDTH = 4;
  constexpr int INDICATOR_STEM_HEIGHT = 9;
  constexpr int INDICATOR_DOT_HEIGHT = 3;
  constexpr int INDICATOR_GAP =
      HUD_HEIGHT - INDICATOR_STEM_HEIGHT - INDICATOR_DOT_HEIGHT;

  constexpr SDL_Color BACKGROUND_COLOR{20, 20, 28, 255};
  constexpr SDL_Color BORDER_COLOR{220, 220, 230, 255};
  constexpr SDL_Color FILL_COLOR{255, 210, 120, 255};
  constexpr SDL_Color WARNING_BORDER_COLOR{230, 50, 50, 255};
  constexpr SDL_Color WARNING_FILL_COLOR{255, 120, 40, 255};
  constexpr SDL_Color DEPLETED_BORDER_COLOR{120, 40, 40, 255};
  constexpr SDL_Color MARK_COLOR{220, 220, 230, 255};

  const auto setColor = [this](SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
  };

  /*
   * The state is read from the lantern every frame, so the bar always
   * shows the current energy without keeping a copy of it.
   */
  const bool lowEnergy = lantern.isLowEnergy();
  const bool depleted = lantern.isDepleted();

  const SDL_Rect barRect{HUD_X, HUD_Y, HUD_WIDTH, HUD_HEIGHT};

  setColor(BACKGROUND_COLOR);
  SDL_RenderFillRect(renderer, &barRect);

  /*
   * The fill is rounded up, so any energy above zero shows at least one
   * pixel. A depleted lantern leaves the bar empty.
   */
  if (!depleted) {
    const float fraction =
        std::clamp(lantern.getEnergyPercentage(), 0.0f, 1.0f);
    const int fillWidth = std::clamp(
        static_cast<int>(std::ceil(fraction * INNER_WIDTH)), 1, INNER_WIDTH);

    const SDL_Rect fillRect{INNER_X, INNER_Y, fillWidth, INNER_HEIGHT};

    setColor(lowEnergy ? WARNING_FILL_COLOR : FILL_COLOR);
    SDL_RenderFillRect(renderer, &fillRect);
  }

  if (depleted) {
    setColor(DEPLETED_BORDER_COLOR);
  } else if (lowEnergy) {
    setColor(WARNING_BORDER_COLOR);
  } else {
    setColor(BORDER_COLOR);
  }
  SDL_RenderDrawRect(renderer, &barRect);

  const int markX = INNER_X + static_cast<int>(std::lround(
                                  Lantern::LOW_ENERGY_THRESHOLD * INNER_WIDTH));

  setColor(MARK_COLOR);
  SDL_RenderDrawLine(renderer, markX, HUD_Y - MARK_OVERHANG, markX,
                     HUD_Y + HUD_HEIGHT - 1 + MARK_OVERHANG);

  if (lowEnergy) {
    const SDL_Rect stemRect{INDICATOR_X, HUD_Y, INDICATOR_WIDTH,
                            INDICATOR_STEM_HEIGHT};
    const SDL_Rect dotRect{INDICATOR_X,
                           HUD_Y + INDICATOR_STEM_HEIGHT + INDICATOR_GAP,
                           INDICATOR_WIDTH, INDICATOR_DOT_HEIGHT};

    setColor(WARNING_BORDER_COLOR);
    SDL_RenderFillRect(renderer, &stemRect);
    SDL_RenderFillRect(renderer, &dotRect);
  }
}

SDL_Color Game::getCrystalColor(CrystalType type) {
  switch (type) {
  case CrystalType::Green:
    return SDL_Color{80, 220, 120, 255};
  case CrystalType::Blue:
    return SDL_Color{80, 150, 255, 255};
  case CrystalType::Yellow:
    return SDL_Color{255, 220, 70, 255};
  case CrystalType::Red:
    return SDL_Color{240, 70, 70, 255};
  case CrystalType::Purple:
    return SDL_Color{180, 90, 240, 255};
  }

  return SDL_Color{255, 255, 255, 255};
}
