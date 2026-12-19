# Compilation

**Status:** Open — phases 1-4 to be verified
**About:** How a SYCL source becomes a host object with embedded device images: the sushisycl++ driver, the clang front-end hooks, device code per target and the consumer's CMake package
**Modules:** none

## Problem

A SYCL source holds host code and kernels in one file. The host code is compiled for the CPU that
runs the program, and every kernel is compiled again for each device the program may meet. At run
time the host code must find the device code of each kernel by name, from inside the binary, with no
file shipped beside it.

The four consumers build their SYCL sources today with `clang++ -fsycl` from intel/llvm; sushiblas
alone compiles more than five hundred of them for `spir64` and `nvidia_gpu_sm_86`. None of them calls a device function defined in another source: a search of the four
repositories finds no `SYCL_EXTERNAL`. sushiengine builds a shared library with kernels, loads it
while the program runs and unloads it again (the `script_device` fixture of `script_host`), so the
device code of a binary has to arrive and leave with that binary.

SushiSYCL therefore needs a compiler entry point that a consumer's CMake can name, that emits
native code for an NVIDIA GPU and code for the CPU, whose cost per source does not grow with the
number of sources in the program, and whose device images live exactly as long as the binary that
holds them.

## Solution

SushiSYCL ships its own driver, `sushisycl++`, written in C++. CMake runs it as the compiler launcher
of a SYCL target, so it receives the real compile line, for example
`sushisycl++ --front-end <clang++> -fsycl -fsycl-targets=nvidia_gpu_sm_86,host -c a.cpp -o a.o`.
A line without `-fsycl` is passed to the front end unchanged. Typed by hand, `sushisycl++ <args>`
uses the front end its configuration names.

The front end is clang's own SYCL support, driven at the `-cc1` level. The library marks one function
template with `[[clang::sycl_kernel_entry_point(KernelName)]]`, in `direct/kernel_entry`, where the
kernel name is the launch argument's type (API, page DIRECT). In the device pass clang emits that
function as a kernel entry point that takes the kernel object by value; in the host pass it replaces
the body with a call to `sycl_kernel_launch<KernelName>(name, object)`, a template SushiSYCL
defines. Both halves of that contract are SushiSYCL's own headers, so the runtime decides how a
kernel is found and launched.

Probe compiles with the intel/llvm clang 23 that sushicore provisions confirmed every piece the
design relies on: the entry point emits `ptx_kernel void @_ZTS8MyKernel(ptr byval(...))`;
`__builtin_sycl_unique_stable_name` names a kernel type; the NVPTX builtins compile to `bar.sync` and
`shfl.sync.bfly.b32`; scoped atomics compile to `atom.relaxed.gpu.global.add.u32`; `_Float16`,
inline PTX and `#embed` work; with `-aux-triple x86_64-pc-windows-msvc` a device `long` has the
host's four bytes.

**Ruling: v0.1.0 runs the intel/llvm clang front end.** Work-group local memory needs a variable
in address space 3. Clang accepts one in a kernel only through `sycl_global_var`, an intel/llvm
attribute that it honours inside a system header and nowhere else; in a user file the same
declaration fails with "SYCL kernel cannot use a non-const static data variable". Upstream clang
23.1 has not been shown to accept such a variable. Every flag and path that depends on the
front end sits behind one seam, `FrontEnd`, so moving to an upstream release changes that seam's
configuration and nothing else (Open question 1). The dependency waits on the owner's approval
(B-4).

**Ruling: one device image per translation unit, with no device link.** A kernel only calls
functions visible in its own source, which the four consumers already satisfy. A changed source
recompiles alone, the program link does no device work, and no step reads the whole program.

**Ruling: images are embedded and registered by their own binary.** The driver writes a header
per source that holds the image bytes with `#embed` and a static registration object. The host pass
includes it first. Loading the binary registers its images with the runtime and unloading it
unregisters them, so a shared library loaded at run time brings its kernels and takes them away.

v0.1.0 has two targets: `nvidia_gpu_sm_<NN>`, compiled to PTX and to a cubin by `ptxas`, and
`host`, which needs no device pass. Any other target name stops the compile with one line that
names it and lists the supported ones.

## Literature review

- **DPC++ (intel/llvm).** Its driver runs a device pass per target, links device code across the
  program by default (`-fsycl-rdc`), splits it with `sycl-post-link`, wraps the images into an
  object and registers them at load. SushiSYCL keeps the pass per target and registration at load.
  It sets aside the program-wide device link, whose cost grows with the program, and SPIR-V as the
  default code, which moves code generation into a run-time JIT.
  [Compiler and runtime design](https://intel.github.io/llvm/design/CompilerAndRuntimeDesign.html).
- **AdaptiveCpp SSCP** (Alpay and Heuveline, "One Pass to Bind Them", IWOCL 2023,
  [doi:10.1145/3585341.3585351](https://doi.org/10.1145/3585341.3585351)). One compiler pass stores
  LLVM IR in the binary and a JIT in the runtime emits code for the device it finds. It cuts compile
  time and builds one binary for every vendor, at the price of a JIT on first launch and LLVM inside
  the runtime. The consumers build for one GPU family known at configure time, so v0.1.0 compiles
  ahead of time; a portable target is Open question 4.
- **AdaptiveCpp SMCP and the hipSYCL clang plugin** (Alpay and Heuveline, "SYCL beyond OpenCL",
  IWOCL 2020). Kernels are outlined by a clang plugin running inside clang's CUDA and HIP
  toolchains. On Windows, LLVM loads a plugin only from a build made to export its symbols for one
  (`LLVM_EXPORT_SYMBOLS_FOR_PLUGINS`), and its maintainers describe that support as partial
  ([LLVM Discourse](https://discourse.llvm.org/t/how-to-create-pass-independently-on-windows/474)).
  The owner's machine runs Windows, so SushiSYCL takes no plugin route.
- **ComputeCpp** (Codeplay, retired in 2023). The device compiler wrote an integration header that
  the host compile included, carrying kernel names and argument layouts. SushiSYCL's generated header
  carries only the image and its registration; names come from the front end's hook.
- **Upstream LLVM SYCL.** `sycl_kernel_entry_point` landed in November 2024 and the host-side
  `sycl_kernel_launch` hook in [PR 152403](https://github.com/llvm/llvm-project/pull/152403), part
  of [LLVM 23.1](https://releases.llvm.org/23.1.0/docs/ReleaseNotes.html). Its driver targets
  `spirv64` only, through `clang-sycl-linker`, and libsycl runs in-order queues on Level Zero
  without Windows. SushiSYCL takes the two hooks and sets the driver and libsycl aside.
- **`#embed`**, adopted for C++26 by [P1967](https://wg21.link/P1967). Clang 23 accepts it in C++
  as an extension; it puts the image in the object without a generated byte array the compiler has
  to parse.
- **CMake 4.5** adds experimental SYCL language support and a `SYCL_HEADERS` file set
  ([Khronos](https://www.khronos.org/blog/cmake-now-speaks-sycl)). It is Open question 3.

## Design

### The passes of one source

`sushisycl++ --front-end clang++ -fsycl -fsycl-targets=nvidia_gpu_sm_86,host -c a.cpp -o a.o`:

1. **Plan.** The driver parses the line into a `CompileRequest`: sources, output, the user's
   flags, and the target list. Each target name resolves through the target table to one
   `DeviceTarget`; a name no target claims stops the compile.
2. **Base line.** `FrontEnd` asks the clang driver for the host compile's `-cc1` job with `-###`.
   That line carries the system include paths, the macros and the language flags the user chose.
3. **Device pass, per GPU target.** `DeviceTarget::device_pass` derives a device `-cc1` line from
   the base line: the triple becomes `nvptx64-nvidia-cuda`, `-aux-triple` takes the host triple, the
   CPU becomes `sm_86`, and the pass adds `-fsycl-is-device`, `-fsycl-unique-prefix=<prefix>`,
   `-D__SYCL_CUDA_ARCH__=860`, `-D__SUSHISYCL_TARGET_HEADER__` naming the NVPTX target's header
   (DEVICE_LIBRARY), libdevice through `-mlink-builtin-bitcode`, and SushiSYCL's device headers
   through `-internal-isystem`. It emits PTX; `ptxas -arch=sm_86` turns that into a cubin.
4. **Image.** The `device_image` writer packs, per target, the cubin, the PTX and the kernel names
   read from the PTX `.entry` lines.
5. **Integration header.** `a.o.sushisycl/a.image.hpp` embeds the image and defines its
   registration object.
6. **Host pass.** The base line plus `-fsycl-is-host`, the same `-fsycl-unique-prefix`, the
   integration header through `-include`, `-D__SUSHISYCL_TARGET_HEADER__` naming the host target's
   header, and `-D__SUSHISYCL_HOST_TARGET__` when `host` is a target. Every host pass names the host
   target's header, because kernel bodies are parsed in the host pass even when no host invoker is
   instantiated. It writes `a.o`.

The prefix is a hash of the source's absolute path and the target list, so a rebuild produces the
same object and a compiler cache keyed on the command line stays valid. Intermediate files go in
`<object>.sushisycl/` and are deleted after the host pass unless `-save-temps` is given.

### Finding a kernel

`sycl_kernel_launch<K>(name, object)` runs in the host pass, in the consumer's binary. For the
`host` target it instantiates the host invoker of `K` right there, so the host device calls the
kernel through a function pointer and looks nothing up. For a GPU it hands the runtime the kernel
name and the binary's anchor: a hidden variable, one per binary, whose address identifies the
binary that registered the image. The registry key is the pair (anchor, kernel name). Two shared
libraries that both instantiate one kernel template keep separate images and separate cached
handles, and unloading one leaves the other untouched.

Each kernel type keeps a slot, a variable template with hidden visibility, so every binary has its
own. A backend handle belongs to one device's context, so the slot holds one handle per device,
indexed by the device's position in the runtime's device list, which is fixed when the runtime
starts. The slot's array is allocated at the kernel's first launch and published with a
compare-and-swap, so two threads that launch the kernel first at the same time share one array and
the loser frees its own; the first launch on a device
resolves the name and stores that device's handle, and every later launch on it reads the handle
with one atomic load. Unregistering an image synchronises every stream of the contexts that loaded
it, because the binary's code is about to leave the process, and then releases its backend modules;
the slot dies with its binary.

### The image format

`foundation/device_image` owns the format: a four-byte magic `SYIM`, `format_version` 1 as a
little-endian `uint32`, then fixed-size records, every field little-endian and written field by
field. A record names a target (kind and architecture string), its kernel names and the offset and
size of each payload (cubin, PTX). Images outlive the code that wrote them: a consumer binary built
against v0.1.0 keeps working with a later runtime, so the reader keeps every version it has shipped
and refuses a newer one with a status that names both. The module README holds the field table.

### Driver configuration

Without `--front-end`, the driver reads `sushisycl.toml` beside its executable, written at install:
`format_version = 1`, `front_end` (the clang++ path) and `cuda_toolkit` (where `ptxas` and
`nvvm/libdevice` are). `SY_FRONT_END` and `SY_CUDA_TOOLKIT` override them. The file is a persistent
format owned by `compiler/driver`.

### The consumer's CMake

`find_package(SushiSYCL)` gives `SushiSYCL::SushiSYCL` (the runtime), `SushiSYCL::Compiler` (the
driver) and `add_sycl_to_target(TARGET <t> [SOURCES <s>...])`, the function sushicore's
`SushiSyclTarget.cmake` already calls for every toolchain other than intel-llvm. It sets the
target's `CXX_COMPILER_LAUNCHER` to the driver with `--front-end`, adds `-fsycl` and
`-fsycl-targets=${SUSHISYCL_TARGETS}` to the listed sources, and links the runtime. The link step
needs nothing else, since no device link exists. SushiSYCL's own tests that hold kernels build the
same way, against the driver built in the same tree.

### Modules and seams

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/device_image` | foundation | The image format: writer, reader, version table |
| `compiler/driver` | compiler | The argument model, `CompileRequest`, the pass pipeline, the interfaces `DeviceTarget`, `FrontEnd` and `ProcessRunner`, `sushisycl.toml` |
| `compiler/nvptx_target` | compiler | The NVPTX pass: flags, libdevice, `ptxas`, the `.entry` scan |
| `compiler/host_target` | compiler | The flags of the host pass when `host` is a target |
| `applications/sushisycl_cxx` | none, a program | `main`: builds the target table and runs the pipeline |

A new target is a new module implementing `DeviceTarget` and one row in the target table that
`main` builds; nothing in `compiler/driver` changes. `ProcessRunner` is the only code that starts
a process, so the small tests run the whole pipeline over recorded `-###` lines with a runner that
records commands and starts nothing. Medium tests compile real sources with the provisioned clang.

### Cost per source

One `-###` query, one device pass and one `ptxas` per GPU architecture, one host pass. The
intel-llvm route runs a host pass, a device pass per target, `sycl-post-link`, `llvm-spirv` for
`spir64`, a wrapping step, and a device link per program. FIRST_RELEASE holds the comparison to a
measurement: a consumer's clean build on SushiSYCL takes at most as long as on intel-llvm.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The device image format with its writer and reader | planned |
| 2 | The driver with the host target: a SYCL source compiles to an object whose kernels run on the host device | planned |
| 3 | The NVPTX target: device pass, ptxas, embedded cubin and PTX, registration and unregistration per binary | planned |
| 4 | The CMake package: add_sycl_to_target and the launcher form, used by consumers and by the in-tree tests | planned |

## Open questions

1. When does SushiSYCL move to an upstream clang release? It needs a supported way to declare
   work-group local memory in a kernel; a test of LLVM 23.1 settles whether it already has one.
2. Should the base line be cached across sources? The `-###` query costs a process start per
   source; a measurement on sushiblas's 535 sources decides it, against linking clang's driver
   library instead.
3. Should the CMake package use CMake 4.5's SYCL language once it leaves experimental status?
4. Is a portable target worth adding, in the manner of AdaptiveCpp SSCP, once a second GPU vendor
   joins the targets?
5. How does a compiler cache wrap the driver? `gpu-development` admits a host-and-device object to
   the cache only after a trial shows two cached builds produce identical slices.
