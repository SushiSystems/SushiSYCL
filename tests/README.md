# tests

The tests mirror `modules/`: the test of
`modules/<tier>/<module>/include/SushiSYCL/<module>/<name>.hpp` is
`tests/<tier>/<module>/test_<name>.cpp`. Each module's tests build one program,
`sy_<module>_tests`, through `sushisycl_add_module_tests` in `cmake/SushiSYCLTests.cmake`. The tests
of a program under `applications/` are in `tests/applications/<application>/` and build one program
through `sushisycl_add_application_tests`.

## Sources with kernels

`KERNEL_SOURCES` of `sushisycl_add_module_tests` names the test sources that launch kernels.
`sushisycl++` compiles each of them twice, as C++17 and as C++26, and both objects are linked into
the module's one program. They read GoogleTest and the common standard headers from a precompiled
header, one for each mode and pass; SushiSYCL's own headers stay out of it, so a source still
includes each one it uses. A test in such a source is named through `SY_IN_MODE(name)` of
`language_mode.hpp`, which adds the mode, so the two copies are two tests. Without a front end
(`docs/getting_started/BUILD_AND_TEST.md`) the build leaves these sources out.

A program that loads the runtime library, `RUNTIME` in the same call or any program whose tests are
`Medium_` in the api tier, is built beside the library and its plugins, where the runtime looks for
its backends.

Every comparison with a tolerance derives its bound from `tolerance.hpp`, the helper the sushicore
package ships; `sushi_test_support` puts it on each test program's include path, so a test writes
`#include "tolerance.hpp"`.

## Which device a test runs on

A small or a medium test runs on the host device, whatever GPU the machine has: CTest sets
`SY_DEVICE_FILTER=host` for it.

`SY_GPU_TARGETS` names GPUs, such as `nvidia_gpu_sm_86;amd_gpu_gfx1036`. The suites `GPU_SUITES`
names, whose promises hold on every device, then run once more on each vendor's GPU, and their
sources are compiled for those GPUs as well; every other source with kernels is compiled for the
host alone. The tests on a GPU are named `<program>.<vendor>_shard_<i>of<N>` and carry the label
`large` and the vendor's name; without such a GPU they are skipped (`skip_without_device.cpp`):

```
sy build -D SY_GPU_TARGETS=nvidia_gpu_sm_86
sy test --label large --filter 'Medium_*'
```

A kernel of such a suite reaches only memory its device can: the elements of a `shared_vector()`
(`shared_vector.hpp`), a buffer or an allocation of its own. A test waits for every kernel it
launches, also for one it expects nothing of: on Windows the host cannot touch shared memory while a
kernel runs, so the next test would end with an access error.

## Sources only a device pass reads

`sushisycl_add_device_checks` lets the device pass of a GPU check a source while the tests are
built, in C++17 and in C++26. The pass writes no code, so no vendor's tool is needed. Such a source
is inside `#if defined(__SYCL_DEVICE_ONLY__)`, because the host pass of the same line cannot parse
it. `device/target_uses.hpp` and `device/atomic_uses.hpp` hold the calls the three GPU targets
share. On Windows the checks for `spir64` need Intel's clang: LLVM's own gives `std::size_t` another
type there than Microsoft's headers, and the configuration says that it leaves them out.

## Kernels without a queue

`one_group.hpp` runs a callable as the kernel of one work-group on the test's own thread, with the
barriers and the local memory of the host backend. A test of kernel-side code uses it to stay
`Small_` and needs neither the front end nor the runtime library.

## Names of questions

`distinct_names.hpp` checks while compiling that no two names are equal. The tests of every runtime
module that declares questions to a device use it.

## Sizes

A test's size is the prefix of its GoogleTest suite. A suite without one is never registered with
ctest, and `sushicore.tools.testing.check_test_sizes` fails on it. A `TEST_P` suite carries the
prefix in its own name and in the name of its instantiation, `Small_<x>`.

| Size | The test may use | Timeout |
| --- | --- | --- |
| `Small_` | One process and one thread, no sleep, no file outside the build tree | 1 s |
| `Medium_` | Threads, files in a temporary folder | 10 s |
| `Large_` | Real hardware, or a run longer than medium allows | 120 s |

The timeout is per case. A case named in `SY_QUARANTINED_TESTS` runs in a test of its own with the
label `quarantined` beside its size.

### Shards

A case run in a process of its own pays the process and runtime start-up, which is most of a small
case. `cmake/SushiSYCLTests.cmake` registers the cases of a program in shards instead: per
program and per size, N CTest tests named `<program>.<size>_shard_<i>of<N>`, each running the
program with `--gtest_filter=<prefix>*:*/<prefix>*` (without the quarantined cases),
`GTEST_TOTAL_SHARDS=N` and `GTEST_SHARD_INDEX=i`. GoogleTest splits the filtered cases between the
shards, so every case runs in exactly one. N is the case count of the size divided by the cases one
shard holds, rounded up: `SY_SHARD_CASES_SMALL` (300), `_MEDIUM` (25) and `_LARGE` (1). The count
comes from the `TEST`, `TEST_F`, `TEST_P`, `TYPED_TEST` and `TYPED_TEST_P` declarations in the
program's sources, so a parametrised suite counts once and N is a floor. A shard's timeout is the
size's timeout times the cases it holds.

Each shard writes its cases to `test_results/gtest/<shard>.xml` in the build tree. The budget reader
of the sushicore package, which `sy test` calls, reads those files, so the per-case limits apply to
a case in a shard. `GTEST_SHUFFLE` and `GTEST_RANDOM_SEED` of the calling environment reach every
shard.

`sy test --label small` runs one size; `sy test --package` also builds `tests/package/`, an
out-of-tree consumer of the installed package. `sy conformance` runs categories of Khronos's SYCL-CTS,
which `tests/package/conformance/` fetches and describes.
