# tests/runtime/group_progress

- `compile_progress_guarantee.cpp`: a stronger promise is a larger number, and no promise is 0.
- `compile_progress_queries.cpp`: no two questions share a name.
- `compile_cooperative_launch.cpp`: the capability is an interface with a name.
- `test_cooperative_launch_commands.cpp`: a command goes to the capability with the launch of its
  caller, and a held one with a copy of the kernel object.

`tests/backend/host/` runs groups that wait for each other, and the tests of the other backends
check which call of their driver such a launch becomes.
