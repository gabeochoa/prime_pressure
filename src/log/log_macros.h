#pragma once

#define log_trace(...)                                                         \
  if (static_cast<int>(LogLevel::LOG_TRACE) >=                                 \
      static_cast<int>(AFTER_HOURS_LOG_LEVEL))                                 \
  log_me(LogLevel::LOG_TRACE, __FILE__, __LINE__, __VA_ARGS__)

#define log_info(...)                                                          \
  if (static_cast<int>(LogLevel::LOG_INFO) >=                                  \
      static_cast<int>(AFTER_HOURS_LOG_LEVEL))                                 \
  log_me(LogLevel::LOG_INFO, __FILE__, __LINE__, __VA_ARGS__)
#define log_warn(...)                                                          \
  if (static_cast<int>(LogLevel::LOG_WARN) >=                                  \
      static_cast<int>(AFTER_HOURS_LOG_LEVEL))                                 \
  log_me(LogLevel::LOG_WARN, __FILE__, __LINE__, __VA_ARGS__)
// do/while(0) is load-bearing, not style: the `assert` is a second statement,
// so unwrapped this expands `if (c) log_error(x);` into `if (c) log_me(x);
// assert(false);` -- the abort escapes the guard and fires unconditionally.
// (Same fix as broadcast_operator; required by afterhours crash_handler.h,
// which calls log_error as an if-branch body.)
#define log_error(...)                                                         \
  do {                                                                         \
    if (static_cast<int>(LogLevel::LOG_ERROR) >=                               \
        static_cast<int>(AFTER_HOURS_LOG_LEVEL))                               \
      log_me(LogLevel::LOG_ERROR, __FILE__, __LINE__, __VA_ARGS__);            \
    assert(false);                                                             \
  } while (0)

#define log_clean(level, ...)                                                  \
  if (static_cast<int>(level) >= static_cast<int>(AFTER_HOURS_LOG_LEVEL))      \
    log_me(level, "", -1, __VA_ARGS__);

#define log_if(x, ...)                                                         \
  {                                                                            \
    if (x)                                                                     \
      log_me(LogLevel::LOG_IF, __FILE__, __LINE__, __VA_ARGS__);               \
  }

#define log_ifx(x, level, ...)                                                 \
  {                                                                            \
    if (x)                                                                     \
      log_me(level, __FILE__, __LINE__, __VA_ARGS__);                          \
  }

#define log_once_per(interval, level, ...)                                     \
  log_once_per_impl(interval, level, __FILE__, __LINE__, __VA_ARGS__)
