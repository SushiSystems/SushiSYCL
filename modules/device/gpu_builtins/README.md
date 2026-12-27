# gpu_builtins

What clang offers the code of every GPU alike. A target of the device tier takes the parts it needs
as base classes. Its headers compile from C++17 on, and only a device pass of the front end compiles
their bodies.

| Header | Holds |
| --- | --- |
| `spaced_atomics.hpp` | `SpacedAtomics<Operations>`, the atomic operations of `target_contract` |
| `scoped_operations.hpp` | `ScopedOperations`, clang's `__scoped_atomic` built-ins, which the code generators of NVIDIA and AMD GPUs take |
| `native_half.hpp` | `NativeHalf`, the conversions of 16-bit numbers through `_Float16` |
| `trap_refusal.hpp` | `TrapRefusal`, the end of a kernel that asks for what the device lacks |
| `unused_sizes.hpp` | `UnusedSizes`, for a target whose compiler takes no group sizes |
| `front_end_memory.hpp` | `FrontEndMemory`, local memory through the two functions the front end replaces |
| `memory_comparison.hpp` | `memcmp`, which no GPU's code can take from a C library |

`SpacedAtomics` casts an address into the memory its `AtomicAccess` names, so the device does not
look up which memory a pointer is in. An object is read and written as an unsigned integer of its
size. Sums use the number's own type. A floating-point minimum or maximum repeats a compare and
exchange until no other work-item came between.

`FrontEndMemory` calls `__sycl_allocateLocalMemory` and `__sycl_dynamicLocalMemoryPlaceholder`. The
front end replaces the first with an array of the kernel, one per call that is inlined into it. It
replaces the second with the memory a launch sizes: a shared array on NVIDIA and AMD GPUs, and a
second kernel argument in SPIR-V.

`memcmp` is there for the standard library: `std::array::fill` and `std::equal` of Visual C++ call it
in a kernel. LLVM turns a `memcpy`, `memmove` or `memset` into code of its own and leaves a `memcmp`
as a call, which `ptxas` refuses.

`TrapRefusal` runs a trap, which NVIDIA and AMD GPUs report as a fault of the kernel. The SPIR-V
translator drops the trap, so on an Intel GPU the kernel goes on with values nobody wrote.

The module depends on `target_contract`.

The checks are in `tests/device/gpu_builtins/`.
