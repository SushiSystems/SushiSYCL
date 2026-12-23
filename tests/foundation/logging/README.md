# tests/foundation/logging

- `test_log.cpp`: a warning reaches SushiLog with its project, module and text, and a call whose
  level is off evaluates no argument. Both read the records through SushiLog's `LogCapture`.
- `compile_sushisycl_log_project.cpp`: the project's name and its level variable.
