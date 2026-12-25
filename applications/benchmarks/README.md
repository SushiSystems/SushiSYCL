# applications/benchmarks

Each folder measures several modules at once with a program of its own, and
`sy bench <name> -- <options>` runs it from the Release tree. A benchmark prints numbers and
decides nothing. `sy bench` without a name runs the benchmarks of single modules, which lie
beside their tests.

| Folder | Measures | Run |
| --- | --- | --- |
| [`compile_time`](compile_time/README.md) | The processor time of compiling the same sources in several build trees, one per toolchain | `sy bench compile_time -- <options>` |
| [`launch`](launch/README.md) | The time of launching an empty kernel through the direct functions and through SYCL, beside a loop over `cuLaunchKernel` | `sy bench launch -- <options>` |

They are built with `sy build --benchmarks --type release`. Their kernels need a clang the tree
knows (`SY_FRONT_END`), and a GPU among `SY_GPU_TARGETS` to run on one.
