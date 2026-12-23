# tests/device/current_target

- `compile_current_target.cpp`: the target comes from the header `__SUSHISYCL_TARGET_HEADER__`
  names. The host's target, which stands without the macro, is used by every test with work-groups.

| Helper | Holds |
| --- | --- |
| `named_target.hpp` | A target for that test |
