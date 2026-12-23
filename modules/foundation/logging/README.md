# logging

An internal module: SushiSYCL's front over SushiLog. It holds no queue, thread or sink.

- `SushiSYCL/logging/log.hpp`: `SY_LOG_TRACE`, `SY_LOG_DEBUG`, `SY_LOG_INFO`, `SY_LOG_WARN`,
  `SY_LOG_ERROR` and `SY_LOG_FATAL`. Each takes a category, a pattern with `{}` and the values.
  A call whose level is off evaluates no value.
- `SushiSYCL/logging/sushisycl_log_project.hpp`: `K_SUSHISYCL_LOG_PROJECT`, the project
  `sushisycl`, whose level `SY_LOG_LEVEL` sets.

A module that logs declares its category in a private `<module>_log_category.hpp`. The default level
is `WARN`. `SY_ENABLE_LOGGING` defined as 0 compiles every call below `ERROR` out of a source.

The module depends on SushiLog, which `sy build` finds as `cli/sushistack.deps.toml` pins it. No other
module names SushiLog in its CMake file.

The tests are in `tests/foundation/logging/`.
