# status

The codes every layer of SushiSYCL returns when an operation ends.

- `SushiSYCL/status/status.hpp`: `Status` and `is_device_fatal()`, which tells the two failures after
  which no queue of the device works again. Kernels include it, so it needs `<cstdint>` alone.
- `SushiSYCL/status/status_name.hpp`: `status_name()`, the name of a status for a log line.
- `SushiSYCL/status/result.hpp`: `Result<Value>`, a value or the status that took its place. Building
  one from `Status::Ok` and reading a value that is not there both end the program.

`Status` is 32 bits wide, and exported functions pass it as it is. `Result` stays inside a header or
inside one library. The module depends on the standard library alone, and its headers compile from
C++17 on.

The tests are in `tests/foundation/status/`.
