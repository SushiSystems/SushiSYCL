# launch_options

What a launch can ask for beside its shape and its kernel. An option follows the kernel:

```cpp
SushiSYCL::launch(commands, shape, kernel, SushiSYCL::DynamicLocal<float>{count});
```

| Header | Holds |
| --- | --- |
| `cooperative.hpp` | `Cooperative{}`, which runs all work-groups at once, so that they may wait for each other |
| `dynamic_local.hpp` | `DynamicLocal<T>{count}`, local memory of `count` elements for each work-group |
| `kernel_scratch.hpp` | `KernelScratch<Shape, Kernel>{size}`, memory of the queue for the kernel, which gets it through `take_scratch()` |

An option is a type with `apply_to(LaunchRequest&)`, the contract `is_launch_option_v` of
`modules/direct/commands/`. A new option is a new header here and changes nothing in `launch`.

The module depends on `commands` and `kernel_entry`. The tests are in
`tests/direct/launch_options/`.
