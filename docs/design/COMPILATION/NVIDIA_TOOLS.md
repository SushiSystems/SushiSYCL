# NVIDIA tools

Compiling a kernel for an NVIDIA GPU takes two files from NVIDIA. `libdevice.10.bc` is the math
library the device pass links, and `ptxas` turns the pass's PTX into a cubin. The `cuda` plugin
adds a third, `cuda.h`, as the reference its own driver declarations are tested against
(BACKENDS). A program that runs needs none of the three: the display driver brings `nvcuda.dll` or
`libcuda.so.1`, and with them the compiler the driver runs on PTX at load time. This page reviews
how SYCL implementations and other LLVM-based compilers obtain the files, and records what
SushiSYCL takes (COMPILATION, Solution).

## Literature review

- **DPC++ (intel/llvm) and Codeplay's oneAPI for NVIDIA GPUs.** The compile line names an installed
  CUDA toolkit with `--cuda-path` ([Get Started
  Guide](https://intel.github.io/llvm/GetStartedGuide.html)). Clang runs `ptxas` from it even when
  `-nocudalib` leaves libdevice out, and the compile fails when `ptxas` is missing ([Codeplay
  support](https://support.codeplay.com/t/oneapi-for-nvidia-cross-compilation/643)). Libspirv, the
  math layer of the NVIDIA target, declares libdevice's `__nv_*` functions and calls them, and the
  CUDA adapter's tracing uses CUPTI from the toolkit. Codeplay's plugin "relies on CUDA being
  installed" on the machine that runs the program too, with CUDA's `bin` and `lib` on the search
  paths
  ([guide](https://developer.codeplay.com/products/oneapi/nvidia/latest/guides/get-started-guide-nvidia)).
- **AdaptiveCpp.** Its generic flow stores LLVM IR at compile time. The running program generates
  PTX from it and hands that to the driver with `cuModuleLoadDataEx`, so no `ptxas` runs
  ([compilation flows](https://github.com/AdaptiveCpp/AdaptiveCpp/blob/develop/doc/compilation.md)).
  Its build finds libdevice in the toolkit and compiles that path into the JIT
  (`ACPP_CUDA_DEVICE_LIBS_PATH`, read in `LLVMToPtx.cpp`), so the machine that runs the program
  needs libdevice where the build machine had it. Its CUDA backend links `CUDA::cudart` and
  `CUDA::cuda_driver`.
- **LLVM's offload runtime.** Its CUDA plugin builds against `dynamic_cuda`, a hand-written subset
  of `cuda.h`, when no toolkit is found, and opens `libcuda` at run time
  ([dynamic_cuda](https://llvm.googlesource.com/llvm-project/+/fd3907ccb583df99e9c19d2fe84e4e7c52d75de9/offload/plugins-nextgen/cuda/dynamic_cuda)).
- **Triton.** Its build pins one version per NVIDIA component in
  `cmake/nvidia-toolchain-version.json`, `ptxas` 13.5.79 today. It downloads `ptxas` from the
  `cuda_nvcc` archive and the headers from `cuda_cudart` on NVIDIA's redistribution server
  (`python/build_helpers.py`), and keeps `libdevice.10.bc` in its own repository
  (`third_party/nvidia/backend/lib`) ([repository](https://github.com/triton-lang/triton)).
- **XLA and JAX.** Hermetic CUDA downloads NVIDIA's component archives, pinned in a version
  dictionary, in place of an installed toolkit. Its rules take `libdevice.10.bc` from the
  `cuda_nvcc` archive, or from `cuda_nvvm` in releases that split it out
  ([rules_ml_toolchain](https://github.com/google-ml-infra/rules_ml_toolchain),
  `gpu/cuda/build_templates`). XLA's Python wheel carries its own copy of libdevice
  (`xla/tsl/platform/default/cuda_root_path.cc`).
- **CUDA.jl** loads the driver and a toolkit from Julia artifacts chosen to match the installed
  driver. On Linux and Windows the user installs only the NVIDIA driver
  ([installation](https://cuda.juliagpu.org/stable/installation/overview)).
- **NVIDIA's redistribution server** holds each toolkit component as its own archive, listed with
  its size and SHA-256 in one JSON manifest per release
  ([redist](https://developer.download.nvidia.com/compute/cuda/redist/)). In release 12.9.2,
  `cuda_nvcc` 12.9.86 holds `bin/ptxas` and `nvvm/libdevice/libdevice.10.bc` in 126,917,884 bytes
  for Windows and 81,100,244 for Linux, and `cuda_cudart` 12.9.79 holds `include/cuda.h` in
  3,521,238 and 1,514,676 bytes. Release 13.5.1 moves libdevice to a separate `libnvvm` archive of
  65,848,939 bytes for Windows, beside a `cuda_nvcc` of 35,595,287.
- **The CUDA licence** lists `libdevice.10.bc` and `cuda.h` among the files a developer may
  redistribute. It does not list `ptxas`
  ([EULA, Attachment A](https://docs.nvidia.com/cuda/eula/index.html)).
- **The driver's JIT cache.** The driver compiles PTX that arrives without a matching cubin and
  caches the result, up to 1 GiB by default on desktops and servers. A driver upgrade empties the
  cache ([environment
  variables](https://docs.nvidia.com/cuda/cuda-programming-guide/05-appendices/environment-variables.html)).

## The choice

DPC++ compiles ahead of time. Its device pass links libdevice, `ptxas` writes a cubin per
architecture, and the PTX goes along for GPUs newer than every cubin. The user's machine compiles
nothing for a GPU it holds a cubin for. SushiSYCL takes that pipeline (COMPILATION, The passes of
one source). AdaptiveCpp's generic flow moves LLVM, libdevice and a JIT onto the user's machine, and
COMPILATION's review sets it aside for v0.1.0.

DPC++ falls short in how the files arrive: a toolkit installed system-wide, found through
`--cuda-path`, and for Codeplay's plugin installed where the program runs as well. No SYCL
implementation reviewed here obtains them another way. Triton, XLA and CUDA.jl fetch pinned archives
from NVIDIA and ask the user for nothing beyond the driver, and SushiSYCL takes their route.

**Ruling: the NVIDIA tools are fetched at setup from two pinned CUDA 12.9 archives.** On a machine
with an NVIDIA GPU, or one that `SUSHI_DEVICES` tells to compile for one, `sy setup` fetches
`cuda_nvcc` 12.9.86 and `cuda_cudart` 12.9.79 for its platform from NVIDIA's redistribution server,
after the user has accepted NVIDIA's licence. It checks each archive against the pinned SHA-256, keeps
`bin/ptxas`, `nvvm/libdevice/libdevice.10.bc` and `include/cuda.h` in the toolkit's own layout under
`toolchains/nvidia-tools` of the dependency root, and deletes the archives. In CUDA 12.6 the same three files take 21.8 MB: `ptxas.exe` 20.2 MB, `cuda.h`
1.1 MB, libdevice 0.5 MB. The pin holds the release, each component's version and each platform's
SHA-256, copied from NVIDIA's manifest. It stands in `cli/sushistack.deps.toml` for this repository
and in sushicore's base fragment for its consumers, whose code does the fetch for both. Every copy travels from NVIDIA's server to the machine that
uses it and none is redistributed, so the licence's silence on `ptxas` does not matter. The owner
approved the fetch on 2026-12-19.

12.9 is pinned and not 13.5 because one 12.9 archive holds both `ptxas` and libdevice, where 13.5
splits them across `cuda_nvcc` and `libnvvm`. The downloads come to 130 MB against 104 MB on
Windows and 83 MB against 87 MB on Linux. The 12.9 `ptxas` covers `sm_86`, the one architecture
the consumers name. A move to 13.x changes the pin and the component that holds libdevice.

**Ruling: `nvidia_gpu_sm_<NN>` runs `ptxas`, and `nvidia_gpu_sm_<NN>-generic` leaves its PTX to the
driver.** PTX alone moves every kernel's compile to the first launch on each machine, so a card a
program is tuned for gets a cubin, and the PTX travels with it for a GPU no cubin fits. An entry that
is there to reach other GPUs is compiled by the driver either way, so a cubin beside it serves nobody
(page PORTABLE_CODE).

**Ruling: the PTX ISA version matches the `cuda` plugin's driver floor or the architecture's own
minimum, whichever is higher.** The device `-cc1` line is derived from the host line, which names
no PTX version, and no CUDA installation is there for clang to read one from. Because the `cuda`
plugin already requires a CUDA 12.0 display driver (BACKENDS), every supported machine accepts PTX
ISA 8.0. The NVPTX target therefore sets `-target-feature +ptx80` for `sm_86` (and any architecture
up to `sm_90`), and raises it only for architectures or features that require a newer ISA, staying
loadable on every driver the plugin supports. `sm_100` takes PTX 8.6 and `sm_120` PTX 8.7, the first
versions LLVM knows them in. Architectures below `sm_70` are refused, because PTX gives their atomic
operations no memory order.

**An installed toolkit can stand in.** `nvidia_tools` in `sushisycl.toml`, or `SY_NVIDIA_TOOLS`,
names the directory that holds the three files. A CUDA toolkit's root has the same layout, so the
setting can point at one and the fetch is skipped on that machine. `nvidia_tools` in the CLI's
configuration sets it for every tree `sy` configures; without it a tree takes the fetched files. The
job `nvidia-target` of `ci.yml` fetches them on Linux and Windows and compiles every kernel of the
tests for `nvidia_gpu_sm_86` with them. COMPILATION phase 5 holds the setting and the fetch.
