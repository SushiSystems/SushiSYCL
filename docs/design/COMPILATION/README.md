# Compilation

**Status:** Open — phases 6, 7, 9-13, 15, 16 to be verified
**About:** How a SYCL source becomes a host object with embedded device images: the sushisycl++ driver, the clang front-end hooks, device code per target and the consumer's CMake package
**Modules:** `modules/foundation/device_image/`, `modules/compiler/`, `applications/sushisycl_cxx/`

## Problem

A SYCL source holds host code and kernels in one file. The host code is compiled for the CPU that
runs the program, and every kernel is compiled again for each device the program may meet. At run
time the host code must find the device code of each kernel by name, from inside the binary, with no
file shipped beside it.

The four consumers build their SYCL sources today with `clang++ -fsycl` from intel/llvm; sushiblas
alone holds 249 translation units including `<sycl/` (out of 1,065 `.cpp` files), compiled for
`spir64` and `nvidia_gpu_sm_86`. None of them calls a device function defined in another source: a
search of the four repositories finds no `SYCL_EXTERNAL`. sushiengine builds a shared library with
kernels, loads it while the program runs and unloads it again (the `script_device` fixture of
`script_host`), so the device code of a binary has to arrive and leave with that binary.

SushiSYCL therefore needs a compiler entry point that a consumer's CMake can name, that emits
native code for an NVIDIA GPU and code for the CPU, whose cost per source does not grow with the
number of sources in the program, and whose device images live exactly as long as the binary that
holds them.

## Solution

SushiSYCL ships its own driver, `sushisycl++`, written in C++. CMake runs it as the compiler
launcher of a SYCL target, so CMake passes the configured compiler after the launcher's own options,
for example `sushisycl++ --front-end <clang++> --launch <clang++> -fsycl
-fsycl-targets=nvidia_gpu_sm_86,host -c a.cpp -o a.o`. `--launch` marks that form, so a source typed
by hand after `sushisycl++` is never taken for a compiler. When `--front-end` is omitted in launcher
form, `sushisycl++` takes the compiler CMake passed; typed by hand, `sushisycl++ <args>` uses the
front end its configuration names. A line without `-fsycl` goes to its own compiler unchanged,
chained through `--passthrough-launcher` when the build sets a compiler cache such as `ccache`. On
Windows `sushisycl++` drives GNU-style `clang++`, the form sushicore's `intel-llvm` toolchain uses;
`clang-cl` MSVC-style flags are refused with one diagnostic naming the GNU driver.

**Ruling: a SYCL line that the driver does not fully understand is refused.** `-fsycl` without
`-fsycl-targets=`, a target no module claims and an unknown `-fsycl-` option each stop the compile
with one line. A default target would run kernels on the CPU of a user who forgot to name the GPU,
and a dropped option would change a kernel without a word.

The front end is clang's own SYCL support, driven at the `-cc1` level. The library marks two
function templates with `[[clang::sycl_kernel_entry_point(KernelName)]]`, in `direct/kernel_entry`:
one for plain ranges that fill their groups (BACKENDS), and one for every other launch. For a named
SYCL kernel (`parallel_for<MyKernel>`), `KernelName` is `MyKernel` directly so
`__builtin_sycl_unique_stable_name(MyKernel)` matches the device symbol of that second entry point
for `sycl::get_kernel_id<MyKernel>()` (API); the one for full ranges is named `FullRange<MyKernel>`.
Unnamed kernels use the launch argument's type as `KernelName`. In the device pass clang emits that
function as a kernel entry point that takes the kernel object by value; in the host pass it replaces
the body with a call to `sycl_kernel_launch<KernelName>(name, object)`, a template SushiSYCL
defines. Both halves of that contract are SushiSYCL's own headers, so the runtime decides how a
kernel is found and launched.

Probe compiles with the intel/llvm clang 23 that sushicore provisions confirmed every piece the
design relies on: the entry point emits `ptx_kernel void @_ZTS8MyKernel(ptr byval(...))`;
`__builtin_sycl_unique_stable_name` names a kernel type; the NVPTX builtins compile to `bar.sync`
and `shfl.sync.bfly.b32`; scoped atomics compile to `atom.relaxed.gpu.global.add.u32`; `_Float16`,
inline PTX and `#embed` work; with `-aux-triple x86_64-pc-windows-msvc` a device `long` has the
host's four bytes.

**Ruling: v0.1.0 runs the intel/llvm clang front end.** Work-group local memory needs a variable
in address space 3, and one per call. `__sycl_allocateLocalMemory`, an intel/llvm builtin, gives
that: a pass of its clang turns every inlined call into a `.shared` array of its own, in C++17 as in
C++26. A plain variable in a kernel fails with "SYCL kernel cannot use a non-const static data
variable", and `sycl_global_var`, intel/llvm's attribute for one, gives a template one variable per
instantiation, so two calls for the same type would share memory. Upstream clang 23.1 has not been
shown to offer either. Every flag and path that depends on the
front end sits behind one seam, `FrontEnd`, so moving to an upstream release changes that seam's
configuration and nothing else (Open question 1). The dependency was accepted on 2026-12-19 under
the owner's delegation: no released clang has been shown to accept the variable, and the seam keeps
the choice in one module. The front end is a build tool that sushicore provisions, and SushiSYCL's
runtime links nothing from it. Its licence is the Apache License 2.0 with LLVM Exceptions.

**Ruling: `direct/kernel_entry` refuses a clang older than 23.** Clang 21 accepts
`sycl_kernel_entry_point` and `-fsycl-is-host`, compiles and links without a warning, and drops
every kernel: the program of a probe ran no launch and exited with 0. The header therefore stops
such a compile with `#error`, which costs nothing per source.

**Ruling: one device image per translation unit, with no device link.** A kernel only calls
functions visible in its own source, which the four consumers already satisfy. A changed source
recompiles alone, the program link does no device work, and no step reads the whole program.

**Ruling: device code is compiled for speed in every build.** Each device pass compiles at `-O3`
whatever the host's level, fuses multiplies and adds across statements as nvcc does, writes line
tables only when asked, and inlines the kernel body into its entry point. The
page [CODE_GENERATION](CODE_GENERATION.md) holds the review of nvcc, clang and DPC++ and every
flag the device line keeps, sets or drops, and the facts a kernel receives as constants.

**Ruling: compile time is designed for and measured.** Each pass reads a precompiled header of its
own, the headers a kernel needs stay clear of the standard library's slow ones, and a kernel adds
one short function to the host object. The page [COMPILE_SPEED](COMPILE_SPEED.md) holds the
measurements and the two further changes that phase 8 decides by measuring them.

**Ruling: images are embedded and registered by their own binary.** The driver writes a header
per source that places the image file with the assembler and holds a static registration object. The
host pass includes it first. Loading the binary registers its images with the runtime and unloading it
unregisters them, so a shared library loaded at run time brings its kernels and takes them away.

**Ruling: a kernel is found by its source and its name.** Two sources of one program may hold
different kernels of one symbol: unnamed lambdas in functions of one name, in unnamed namespaces. A
key that names the binary alone would launch either one's code for both. Every source therefore has
an address of its own, `K_SOURCE_ANCHOR`, and the registry's key is the pair of that address and the
name. Decided on 2026-12-24 under the owner's delegation.

Four kinds of target exist: `host`, which needs no device pass, `nvidia_gpu_sm_<NN>`, compiled to
PTX and, unless its name ends in `-generic`, to a cubin by `ptxas`, `amd_gpu_gfx<NNNN>` and the generic
names of AMD's families, compiled to a code object, and `spir64`, compiled to SPIR-V. Each GPU target
is a module behind `DeviceTarget` with payload kinds of its own. Two words stand for several of them
(page PORTABLE_CODE). Any other name stops the compile with one line that lists the supported ones.

**Ruling: one front end compiles for every target.** It parses the source for each device and writes
LLVM code. A second run of the same clang (NVIDIA), AMD's own LLVM or `llvm-spirv` turns that into
what the device loads. A second front end for AMD would parse the same headers under other rules,
and two `FrontEnd`s would have to agree on every flag.

**Ruling: the NVIDIA tools come from pinned NVIDIA archives fetched at setup, and no CUDA
installation is needed.** The NVPTX target needs `ptxas` and `libdevice.10.bc`. `sy setup` takes both
files from CUDA 12.9's `cuda_nvcc` archive and `cuda.h` from `cuda_cudart` for the `cuda` plugin's
declaration test, each checked against its pinned SHA-256, and sushicore does the same for a consumer
on `sushisycl`. The program's user needs only the display driver. The page [NVIDIA_TOOLS](NVIDIA_TOOLS.md) holds the review of how other
implementations obtain these files, the pin, and the rule that sets the PTX version. The owner
approved the dependency on 2026-12-19.

The pages [AMD_TOOLS](AMD_TOOLS.md) and [INTEL_TOOLS](INTEL_TOOLS.md) hold the reviews and rulings
for the other two vendors; the plugins are in BACKENDS and the primitives in DEVICE_LIBRARY.

## Literature review

- **DPC++ (intel/llvm).** Its driver runs a device pass per target, links device code across the
  program by default (`-fsycl-rdc`), splits it with `sycl-post-link`, wraps the images into an
  object and registers them at load. SushiSYCL keeps the pass per target and registration at load.
  It sets aside the program-wide device link, whose cost grows with the program, and SPIR-V as the
  default code, which moves code generation into a run-time JIT.
  [Compiler and runtime design](https://intel.github.io/llvm/design/CompilerAndRuntimeDesign.html).
  Its NVIDIA target compiles with an installed CUDA toolkit; page NVIDIA_TOOLS compares how each
  implementation obtains NVIDIA's files, and page CODE_GENERATION compares its device flags with
  nvcc's.
- **AdaptiveCpp SSCP** (Alpay and Heuveline, "One Pass to Bind Them", IWOCL 2023,
  [doi:10.1145/3585341.3585351](https://doi.org/10.1145/3585341.3585351)). One compiler pass stores
  LLVM IR in the binary and a JIT in the runtime emits code for the device it finds. It cuts compile
  time and builds one binary for every vendor, at the price of a JIT on first launch and LLVM inside
  the runtime. The consumers build for one GPU family known at configure time, so v0.1.0 compiles
  ahead of time. Page [PORTABLE_CODE](PORTABLE_CODE.md) says what a binary for every GPU takes.
- **AdaptiveCpp SMCP and the hipSYCL clang plugin** (Alpay and Heuveline, "SYCL beyond OpenCL",
  IWOCL 2020). Kernels are outlined by a clang plugin running inside clang's CUDA and HIP
  toolchains. On Windows, LLVM loads a plugin only from a build made to export its symbols for one
  (`LLVM_EXPORT_SYMBOLS_FOR_PLUGINS`), and its maintainers describe that support as partial
  ([LLVM Discourse](https://discourse.llvm.org/t/how-to-create-pass-independently-on-windows/474)).
  The owner's machine runs Windows, so SushiSYCL takes no plugin route.
- **ComputeCpp** (Codeplay, retired in 2023). The device compiler wrote an integration header that
  the host compile included, carrying kernel names and argument layouts. SushiSYCL's generated
  header carries only the image and its registration; names come from the front end's hook.
- **Upstream LLVM SYCL.** `sycl_kernel_entry_point` landed in November 2024 and the host-side
  `sycl_kernel_launch` hook in [PR 152403](https://github.com/llvm/llvm-project/pull/152403), part
  of [LLVM 23.1](https://releases.llvm.org/23.1.0/docs/ReleaseNotes.html). Its driver targets
  `spirv64` only, through `clang-sycl-linker`, and libsycl runs in-order queues on Level Zero
  without Windows. SushiSYCL takes the two hooks and sets the driver and libsycl aside.
- **`#embed`**, adopted for C++26 by [P1967](https://wg21.link/P1967). Clang 23 accepts it in C++
  as an extension; it puts the image in the object without a generated byte array the compiler has
  to parse.
- **CMake 4.5** adds experimental SYCL language support and a `SYCL_HEADERS` file set
  ([Khronos](https://www.khronos.org/blog/cmake-now-speaks-sycl)). It is Open question 2.

## Design

### The passes of one source

`sushisycl++ --front-end clang++ -fsycl -fsycl-targets=nvidia_gpu_sm_86,host -c a.cpp -o a.o`:

1. **Plan.** The driver recursively expands `@<file>` response files, in the GNU quoting CMake
   writes for clang++ on every system, and takes the SYCL options out of the line. Each target name
   resolves through the target table to one `DeviceTarget`. A line that names a GPU is also parsed
   for its source, output and dependency file (`-MD`, `-MMD`, `-MF`). A line for `host` alone goes
   straight to the host pass, so it costs one process beside the compiler itself.
2. **Base line, with a GPU target.** `FrontEnd` asks the clang driver for the plain host compile's
   `-cc1` job with `-###`. That line carries the system include paths, the macros and the language
   flags the user chose. `parse_host_job` splits it into what a device pass shares and what stays
   with the host. Two jobs, a line with two sources, are refused, since each source gets an image of
   its own. No job, a line that only links, goes straight to the host pass.
3. **Device pass, per GPU target.** `DevicePipeline` gives the pass the language flags, the host's
   triple and CPU as `-aux-triple` and `-aux-target-cpu`, `-ffp-contract=fast` and signed integers
   that do not wrap unless the user's line says so (page CODE_GENERATION), and the pass's own
   precompiled header (page COMPILE_SPEED). The target's `DeviceCompiler` adds the rest: its triple,
   CPU and features, the optimisation level, the line tables, its libraries and
   `-D__SUSHISYCL_TARGET_HEADER__`, which names the header of its primitives (DEVICE_LIBRARY). When
   the user asked for a dependency file, the pass writes one of its own. Inside the entry point, a
   `static_assert` checks `sizeof(LaunchArgument)` against `CurrentTarget::K_MAX_KERNEL_PARAM_BYTES`,
   so every target enforces its own parameter limit.
4. **The target's own tools.** `DeviceCompiler::finish` reads the names of the kernels and makes the
   forms the device loads. For NVIDIA a second run of clang writes PTX (page CODE_GENERATION) and
   `ptxas` adds a cubin. For AMD, AMD's clang and `ld.lld` write a code object, and `llvm-spirv`
   writes SPIR-V. NVIDIA's names are read from the PTX, so a source without a kernel starts no
   `ptxas`.
5. **Image.** The `device_image` writer packs, per target, the names and the forms. If no target
   produced a kernel there is no image, and the driver prints one line that says so.
6. **Host pass, beside steps 3 to 5.** The `-cc1` line of step 2, plus `-fsycl-is-host`,
   `-D__SUSHISYCL_HOST_TARGET__` when `host` is a target, and the integration header
   `a.o.sushisycl/integration.hpp` through `-include`. The header reserves the section `.syimage` for
   the image and defines an `ImageRegistration` (`modules/api/image_registration/`), which hands the
   bytes and the address of `K_SOURCE_ANCHOR` to the runtime. The pass starts first and writes its
   object and its messages into the folder of the compile. A device pass that fails ends it, and
   the user reads that pass's errors alone. It defines no `__SUSHISYCL_TARGET_HEADER__`: the computed
   include falls back to the host target's header, which a source compiled without `-fsycl` needs as
   well, because kernel bodies are parsed there even when no host invoker is instantiated.
7. **The object.** `fill_section()` appends the image to the finished object and points the section
   at it, in ELF and in COFF, and the driver moves the object to `a.o` in one step, so no `a.o`
   without its device code is ever there. The driver then adds what the device passes read to the
   user's dependency file, lists each path once and leaves out its own temporary files, so that Ninja
   sees edits to headers only a device reads.

The image has to be known before the host pass where that pass makes more than one object: a line
that also links, one that writes assembly or LLVM code, and one with `-save-temps`, `-MJ` or
`-fproc-stat-report`, whose files clang's driver writes. The user's own line then runs after the
device passes, with `-Xclang -fsycl-is-host`. A probe showed that clang's driver writes the `-cc1`
line of step 2 for it with the added flags and nothing else changed. Its integration header places
the image with `.incbin`, or with `#embed` when the line writes no object (page COMPILE_SPEED).

A line that preprocesses runs the host pass alone. A line that checks the syntax or writes a
precompiled header runs every pass and no vendor's tool.

Intermediate files go in `<object>.sushisycl/` and are deleted at the end unless `-save-temps` is
given. Windows starts no program with a line over 32,766 characters, so the
runner's Windows adapter then passes the arguments through a file of its own in the temporary
folder, as clang's driver does.

### Finding a kernel

`sycl_kernel_launch<K>(name, object)` runs in the host pass, in the consumer's binary. For the
`host` target it instantiates the host invoker of `K` right there and stores its address in the
kernel's slot, so the host device calls the kernel through a function pointer and reads no image.
For a GPU it hands the runtime the kernel's name and the address of the source's `K_SOURCE_ANCHOR`,
a constant with internal linkage, which the registration object of the same source names too. Two
shared libraries that both instantiate one kernel template keep separate images and separate cached
handles, and unloading one leaves the other untouched.

Each kernel type keeps a slot, a variable template with hidden visibility, so every binary has its
own. A backend handle belongs to one device's context, so the slot holds one handle per device,
indexed by the device's position in the runtime's device list, which is fixed when the runtime
starts. The slot embeds an inline array of 16 atomic handles, avoiding heap allocation, CAS races
and destructor leaks when a binary unloads, and eliminating one pointer indirection on the launch
path; a kernel on a device behind the sixteenth is looked up at each launch. The first launch on a
device resolves the name and stores that device's handle, and every later launch on it reads the
handle with one atomic load. When two sources of one binary instantiate the same template kernel
with external linkage, the linker keeps one slot, which names one of the two sources, and that
source's image serves every launch. Both images hold the kernel when both sources were compiled for
the same targets, which a CMake target ensures. Unregistering a binary drops
its records and leaves the release of its backend modules to the runtime's next call (RUNTIME).
The slot dies with its binary, which the program unloads only after draining the queues that ran
its kernels.

On Windows, host code uses the MSVC C++ ABI while NVPTX uses `-aux-triple x86_64-pc-windows-msvc`.
The spike of FIRST_RELEASE compared the offsets of a captured lambda's fields between the two; no
test of the tree does. It found one difference: on Windows the host pass ignores the standard
`[[no_unique_address]]`, with a warning, and the device pass honours it, so the fields after such a
member move while `sizeof` can stay the same. No consumer uses the attribute. Until the front end
treats it alike in both passes, the driver turns that warning into an error for a source it compiles
for a GPU.

### The image format

`foundation/device_image` owns the format: a four-byte magic `SYIM`, `format_version` 1, then
fixed-size records of 4-byte fields, every number little-endian and written field by field. A record
names its target as the compile line spells it (`nvidia_gpu_sm_86`), its kernel names in ascending
order, and its payloads, each a four-character kind with an offset and a size. The reader hands the
payloads over without reading their kind, and the plugin that runs the target reads its own kinds:
`cuda` takes `CUBN` and `PTX `. A target added later brings its kinds and no new format version.

A payload is used where it lies. It starts at a multiple of 16 bytes, so a driver can read a cubin,
which is an ELF file, in place, and a zero byte that its size does not count follows it, since
`cuModuleLoadDataEx` takes PTX as a string that ends with one. The integration header therefore
aligns the embedded image to 16 bytes. Offsets have 32 bits: a Windows object holds no section over
4 GiB.

The header's one flag says that the device code assumes every id fits in `int` (page
CODE_GENERATION).

Images outlive the code that wrote them: a consumer binary built against v0.1.0 keeps working with a
later runtime, so the reader keeps every version it has shipped and refuses any other with a status
and the version it met. It checks every field before it uses it. The module README holds the field
table and an example byte by byte.

The module is internal: no consumer includes its headers and they are not installed. It builds as a
static library that the runtime library and the driver both link, so neither exports it, the driver
needs no runtime library beside it, and the linker leaves the writer out of the runtime.

### Driver configuration

Without `--front-end` and `--launch`, the driver takes the front end from `SY_FRONT_END`, else from
`sushisycl.toml` beside its executable, which the configure writes in the build tree and the install
copies: `format_version = 1`, then a path in single quotes for each of `front_end` (the clang++),
`nvidia_tools` (the directory holding `bin/ptxas` and `nvvm/libdevice/libdevice.10.bc`, such as a
CUDA toolkit's root; page NVIDIA_TOOLS) and `amd_tools` (the `lib/llvm` folder of a ROCm; page
AMD_TOOLS). `SY_NVIDIA_TOOLS` and `SY_AMD_TOOLS` come before the file. A target whose tools are not
named stops the compile with one line that names the setting. The file is a persistent format owned
by `compiler/driver`.

### The consumer's CMake

`find_package(SushiSYCL)` gives `SushiSYCL::SushiSYCL` (the runtime), `SushiSYCL::Compiler` (the
driver) and `add_sycl_to_target(TARGET <t> [SOURCES <s>... [PRECOMPILED_FROM <d>]])`, the function
sushicore's `SushiSyclTarget.cmake` already calls for every toolchain other than intel-llvm. It sets
the target's `CXX_COMPILER_LAUNCHER` to the driver with `--front-end` and `--launch`, preserving any
existing `CMAKE_CXX_COMPILER_LAUNCHER` (such as `ccache`) via `--passthrough-launcher` for non-SYCL
sources so compiler caching is never wiped out. A launcher that `SUSHISYCL_DRIVER_LAUNCHER` names
runs the driver itself in place of the tree's, so sushicore's memory gate counts the passes of a
source as one compile. A second call for the target keeps that launcher. The function adds `-fsycl`
and `-fsycl-targets=${SUSHISYCL_TARGETS}` to the listed sources, with the words in that list
expanded, and links the runtime. The link step needs nothing else, since no device link exists.
SushiSYCL's own tests that hold kernels build the same way, against the driver built in the same
tree (`cmake/SushiSYCLKernels.cmake`).

One installed build type serves every build type of a consumer, because all of them share one binary
interface (sushicore pins it). The package therefore ignores a `CMAKE_MAP_IMPORTED_CONFIG_<TYPE>` that
names other build types.

**Ruling: a release carries the installed tree, and nobody builds SushiSYCL to use it.** The job
`package` of `ci.yml` builds it for Windows and Linux on x86-64 on every pull request and every code push
to `main`, and `release.yml` attaches the archives of its own run with their SHA-256. A source build on each machine was the
other way. It takes a C++26 compiler and SushiLog's sources on a consumer's machine, and two
machines then hold two different binaries under one version. The archive of a release names no path of
the machine that built it: `front_end` and `nvidia_tools` are empty in its `sushisycl.toml`, and the
one who installs it fills them in. sushicore's `setup` is to do that for the consumers (FIRST_RELEASE).
An archive that `sy package` writes on another machine keeps the paths its tree was configured with.
The Linux archive is built on Ubuntu 24.04, whose glibc 2.39 is the oldest it runs on.

CMake's own `target_precompile_headers(<t> PRIVATE <sycl/sycl.hpp>)` precompiles the header for every
pass of a target whose sources all hold kernels, and `REUSE_FROM` lends it to targets with the same
options. Sources named with `SOURCES` read the header such a target precompiles when
`PRECOMPILED_FROM` names it (page COMPILE_SPEED).

### Modules and seams

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/device_image` | foundation | The image format: writer, reader, version table |
| `api/image_registration` | api | `ImageRegistration`, the object that ties an image to the binary that holds it |
| `compiler/driver` | compiler | The argument model, `DevicePipeline`, the split of the host's job, the interfaces `DeviceTarget`, `DeviceCompiler`, `ProcessRunner` and `FileStore`, `FrontEnd`, `sushisycl.toml` |
| `compiler/nvptx_target` | compiler | The NVPTX pass: flags, the PTX version per architecture, libdevice, clang's second run, the rewrites of the PTX, `ptxas`, the `.entry` scan |
| `compiler/amdgcn_target` | compiler | The AMD pass: flags, the device libraries, AMD's clang and `ld.lld`, the symbols of the code object |
| `compiler/spirv_target` | compiler | The SPIR-V pass: flags, `llvm-spirv`, the entry points of the module |
| `compiler/host_target` | compiler | The flags of the host pass when `host` is a target |
| `applications/sushisycl_cxx` | none, a program | `main`: builds the target table and runs the pipeline |

A new target is a new module implementing `DeviceTarget` and one row in the target table that `main`
builds; nothing in `compiler/driver` changes. `ProcessRunner` is the only code that starts a process
and `FileStore` the only one that reaches a file, so the small tests run the whole pipeline over
recorded `-###` lines with a runner that starts nothing and files in memory. The device pass of each
GPU target also checks the sources of its primitives while the tests are built
(`sushisycl_add_device_checks`), which needs no vendor's tool. The tests that hold kernels are built
through the driver itself, when the build has a front end.

### Cost per source

One `-###` query, one device pass per GPU architecture and one host pass. An NVIDIA architecture
adds a second run of clang and, unless it is a generic one, one `ptxas`. A line for `host` alone
runs the host pass only. The intel-llvm route runs a host pass, a device pass per target,
`sycl-post-link`, `llvm-spirv` for `spir64`, a wrapping step, and a device link per program. Page
COMPILE_SPEED says where the time of a source goes. FIRST_RELEASE holds the comparison to a
measurement: a consumer's clean build on SushiSYCL takes at most as long as on intel-llvm.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The device image format with its writer and reader | verified |
| 2 | The driver with the host target: a SYCL source compiles to an object whose kernels run on the host device | verified |
| 3 | The NVPTX target: device pass, ptxas, embedded cubin and PTX, registration and unregistration per binary | verified |
| 4 | The CMake package: add_sycl_to_target, the installed driver and its `sushisycl.toml` | verified |
| 5 | The NVIDIA tools: the pinned fetch in `sy setup` and the `nvidia_tools` setting the driver reads | verified |
| 6 | The AMD target: device pass, AMD's clang and device libraries, `ld.lld`, code objects in the image (page AMD_TOOLS) | built |
| 7 | The SPIR-V target: device pass, `llvm-spirv`, SPIR-V modules in the image (page INTEL_TOOLS) | built |
| 8 | Compile speed: a precompiled header per pass, the header budget and the measured choice of cubin reuse and concurrent passes (page COMPILE_SPEED) | verified |
| 9 | Generic AMD targets: amd_gpu_gfx10-3-generic, gfx10-1-generic, gfx11-generic and gfx12-generic as code objects of version 6 (page PORTABLE_CODE). Done when: the kernel tests pass on the owner's Radeon from a generic image | built |
| 10 | A spike of one parse for several GPUs (page PORTABLE_CODE). Done when: the page holds the build time of the kernel tests and of one sushiblas source for three GPUs, with one parse and with three, and says whether the route is taken | planned |
| 11 | PTX without a cubin for an entry of the list that asks for it (page PORTABLE_CODE). Done when: the page holds the time of a Debug build of sushiblas and of its first and second test run, with and without cubins, and says which one Debug takes. Missing: that measurement; the entry itself works | building |
| 12 | Kept code: the cuda and level_zero plugins store what their driver finished and load it at the next start (page PORTABLE_CODE). Done when: a second start from PTX, with the cache of the driver off, takes as long as a start from cubins | planned |
| 13 | A trial of launch values as constants (page PORTABLE_CODE). Done when: the page holds the time on the RTX 3080 Ti of one sushiblas GEMM kernel with its extents as constants and as launch values, and says whether a run-time compiler gets a phase | planned |
| 14 | The words this-machine and any-machine for the targets of a build, expanded once per tree (page PORTABLE_CODE). Done when: the CMake package compiles a program for each word, its compile lines hold names of architectures alone, and the any-machine program runs on the RTX 3080 Ti | verified |
| 15 | The assumption that SYCL ids fit in `int`: set by the driver, stated to the compiler, recorded in the image and checked at a launch (page CODE_GENERATION). Missing: all but the flag in the image format | building |
| 16 | The device passes of several GPUs at the same time, beside the host pass (page COMPILE_SPEED). Done when: gemv.cpp and run_product_f16.cpp of sushiblas for two GPUs take less time than one pass after the other by more than the spread, and the page holds the memory of the step | planned |

## Open questions

1. When does SushiSYCL move to an upstream clang release? LLVM 23.1.7 takes 22.0 s for a device pass
   that costs intel/llvm 7.2.1 33.4 s (page COMPILE_SPEED). It needs a way to declare work-group
   local memory in a kernel, and it puts the initialisers of variables in headers into GPU code.
2. Should the CMake package use CMake 4.5's SYCL language once it leaves experimental status?
3. Does a compiler in the running program, in the manner of AdaptiveCpp SSCP, get a phase? Phase 13
   measures the one gain the portable targets cannot give (page PORTABLE_CODE).
4. How does a compiler cache wrap the driver? `gpu-development` admits a host-and-device object to
   the cache only after a trial shows two cached builds produce identical slices.
5. Does a kernel in SPIR-V that computes in `double` reach an Intel GPU without 64-bit numbers? Arc
   GPUs have none, and the driver then refuses the whole module. DPC++ splits images by the aspects
   their kernels use. The consumers' kernels on an Intel GPU decide whether SushiSYCL needs that.
6. Do generic targets such as `gfx11-generic` load through the HIP runtime of AMD's Windows driver?
   Phase 9 builds them, and the owner's Radeon answers it. They need code object version 6 and
   cost some speed, which sushiblas's kernels measure.
7. Does the SPIR-V target need native binaries from `ocloc` beside the kept code of phase 12? They
   remove the first compile too. The consumers' launch times on an Intel GPU decide.
8. The translator or LLVM's SPIR-V back end? DPC++ and AdaptiveCpp use the translator, the back end
   has been an official LLVM target since LLVM 20, and the clang 23 nightly holds both. The
   consumers' kernels compiled through each and run on an Intel GPU decide.
9. How much would a promise that a kernel's pointers do not alias speed the consumers'
   memory-bound kernels? v0.1.0 makes none (page CODE_GENERATION). The same kernels on the
   RTX 3080 Ti, compiled once as they are and once with their pointers as separate `noalias`
   parameters, measure it, and decide whether a kernel property adds the promise.
