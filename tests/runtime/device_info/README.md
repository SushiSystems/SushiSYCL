# tests/runtime/device_info

- `test_device_query.cpp`: every type of answer comes back unchanged, and an answer of another type
  is refused.
- `test_device_facts.cpp`: the table gives the last value set and finds a key by its name.
- `compile_core_queries.cpp`, `compile_core_aspects.cpp`: no two keys share a name.
- `compile_device_kind.cpp`: the width of the kind.

| Helper | Holds |
| --- | --- |
| `distinct_names.hpp` | The compile-time check that no two names are equal |
