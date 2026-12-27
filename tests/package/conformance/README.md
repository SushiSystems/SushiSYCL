# tests/package/conformance

Runs the buffer and accessor categories of Khronos's
[SYCL-CTS](https://github.com/KhronosGroup/SYCL-CTS) against an installed SushiSYCL. `sy conformance`
installs a built tree, builds this project against the install and runs each category as one test:
`accessor_basic`, `accessor_generic`, `accessor_placeholder`, `buffer`, `host_accessor` and
`local_accessor`. Criterion 1 of the design topic FIRST_RELEASE asks for them.

`CMakeLists.txt` fetches the suite at one commit, with its two submodules Catch2 and OpenCL-Headers, into
the build tree. None of it lies in this repository and none of it ships.

| File | Holds |
| --- | --- |
| `sycl_cts.patch` | What is changed in the fetched sources; FIRST_RELEASE, "Where SYCL-CTS stands", gives the reason of each change |
| `AdaptSushiSYCL.cmake` | How the suite compiles a program with `sushisycl++` |

## Running it

```bash
sy build --type release
sy conformance                                      # on the host device
sy conformance -D SY_GPU_TARGETS=nvidia_gpu_sm_86   # also on that GPU
```

The tree has to hold `sushisycl++`, so a `--lean` build does not serve. The suite is built in
`build/default-release/conformance/`, and a second run compiles only what a changed install reaches.

Each category prints the device its program ran on and the last line of Catch2:

```
test_buffer on <device>: All tests passed (<n> assertions in <m> test cases)
```

`SY_DEVICE_FILTER` leaves a test one device, the host or the GPU of its vendor. The command fails when a
category fails, when a program names no device, and when it ends without its summary.

## Moving to a newer suite

Change `GIT_TAG` in `CMakeLists.txt`, delete `build/default-release/conformance/` and run the command. A
patch that does not apply stops the configure step. A category that appears in the suite is left out
until `categories` names it.
