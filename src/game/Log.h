#ifndef FAIRY_LIGHTS_LOG_H
#define FAIRY_LIGHTS_LOG_H

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

/*
 * Lightweight debug logging for Fairy Lights.
 *
 * Debug logs are compiled in only when FAIRY_LIGHTS_DEBUG_LOGS is 1, which
 * the CMake option of the same name sets. They are disabled by default.
 */
#ifndef FAIRY_LIGHTS_DEBUG_LOGS
#define FAIRY_LIGHTS_DEBUG_LOGS 0
#endif

namespace Log {
/**
 * @brief Whether [DEBUG] messages are written.
 *
 * Code that only exists to prepare a debug message should be guarded by
 * this constant, so it is removed from builds without debug logs.
 */
inline constexpr bool DEBUG_ENABLED = FAIRY_LIGHTS_DEBUG_LOGS != 0;

/**
 * @brief Writes one log line as "[LEVEL] [Category] Message".
 *
 * Logs go to the standard error stream, kept apart from the messages for
 * the player, which use the standard output.
 */
inline void write(const char* level, const char* category,
                  const std::string& message) {
  std::cerr << '[' << level << "] [" << category << "] " << message << '\n';
}
} // namespace Log

/**
 * @brief Writes a [DEBUG] message when debug logs are enabled.
 *
 * The message is a stream expression, for example
 * FL_LOG_DEBUG("Lantern", "Energy: " << before << " -> " << after << ".").
 * Numbers are written with one decimal unless the message sets another
 * precision. When debug logs are disabled the message is not evaluated, so
 * it must not have side effects.
 */
#define FL_LOG_DEBUG(category, message)                                        \
  do {                                                                         \
    if (Log::DEBUG_ENABLED) {                                                  \
      std::ostringstream logStream;                                            \
      logStream << std::fixed << std::setprecision(1) << message;              \
      Log::write("DEBUG", category, logStream.str());                          \
    }                                                                          \
  } while (0)

#endif // FAIRY_LIGHTS_LOG_H
