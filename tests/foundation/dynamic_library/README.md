# tests/foundation/dynamic_library

- `test_dynamic_library.cpp`: a library is loaded by its path and gives its function; a missing symbol
  is null, a missing file has a reason, a bare name is not looked for beside the program, and a
  library told to stay outlives its last reference.
- `test_library_location.cpp`: the library around an address is found, an address on the stack has
  none, and a pinned library outlives its last reference.
- `test_function_finder.cpp`: a function is found with its name, and the first missing one is named
  unless it is optional.
- `test_named_function.cpp`: a function keeps its name when another one takes its place.
- `test_loaded_functions.cpp`: a table of functions keeps its library loaded, and a library without
  one of them gives no table but its name.

| Helper | Holds |
| --- | --- |
| `loadable_library.cpp` | The source of the three libraries these tests load, two of which stay loaded |
