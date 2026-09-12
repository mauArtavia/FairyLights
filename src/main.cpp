#include "game/Game.h"

/**
 * @brief Application entry point.
 * 
 * Creates the main Game instance and starts the game loop.
 * 
 * @return The exit status returned by Game::run().
 */
int main() {
  Game game;
  return game.run();
}