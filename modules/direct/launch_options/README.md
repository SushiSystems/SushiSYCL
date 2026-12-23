# launch_options

What a launch can ask for beside its shape and its kernel. An option follows the kernel:

```cpp
SushiSYCL::launch(commands, shape, kernel, SushiSYCL::DynamicLocal<float>{count});
```

| Header | Holds |
| --- | --- |
| `dynamic_local.hpp` | `DynamicLocal<T>{count}`, local memory of `count` elements for each work-group |

An option is a type with `apply_to(LaunchRequest&)`, the contract `is_launch_option_v` of
`modules/direct/commands/`. A new option is a new header here and changes nothing in `launch`.

The module depends on `commands`. The tests are in `tests/direct/launch_options/`.
