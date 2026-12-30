# launch

`launch<Name>(commands, shape, kernel)`, the function every kernel launch goes through.

```cpp
SushiSYCL::launch(queue, SushiSYCL::Range64<1>(count), [=](SushiSYCL::Index64<1> index)
                  { sums[index] = left[index] + right[index]; });
```

`commands` is any object that takes commands, and `shape` any index space; their contracts are in
`modules/direct/commands/`. The bytes of the kernel object travel to the device, so one whose
destructor does something is refused, and it is copied before the call returns. `Name` may be left
out: the kernel is then named by its type.

What follows the kernel is an option of `modules/direct/launch_options/`, such as local memory sized
at launch.

A shape without a work-item gives no command and returns `Status::Ok`. A shape with a work-group
size of 0, or one the kernel does not take (`KernelNeeds`), returns `Status::InvalidGroupSize`; the
receiver checks that the groups divide the range and that the device has what the kernel asks for.

A source that calls `launch` is compiled by `sushisycl++` with `-fsycl`. Any other compiler stops at
a `static_assert` that says so.

A plain range that fills its groups launches the kernel `FullRange<Name>`, which compares no
work-item with the end of the range (`modules/direct/kernel_entry/`). Any other launches `Name`.

The module depends on `commands`, `kernel_entry`, `status` and `target_contract`.
