# tests/foundation/status

- `test_status.cpp`: only two statuses end the device.
- `test_status_name.cpp`: each status has a name of its own.
- `test_result.cpp`: a result holds a value or a failure and hands over a value that only moves. The
  two misuses that end the program are medium, since each starts a process.
