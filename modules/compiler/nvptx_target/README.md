# nvptx_target

An internal module: `applications/sushisycl_cxx` puts it in the target table of `sushisycl++` and no
consumer includes its headers.

- `SushiSYCL/nvptx_target/nvptx_target.hpp`: `NvptxTarget`, the targets `nvidia_gpu_sm_<NN>`: 70,
  72, 75, 80, 86, 87, 89, 90, 100 and 120, and each with `-generic` after it. Older GPUs have no
  memory orders in PTX.
- `SushiSYCL/nvptx_target/nvptx_compiler.hpp`: `NvptxCompiler`, their device pass.

`any-machine` holds `nvidia_gpu_sm_75-generic`. `this-machine` holds the newest architecture whose cubin
each NVIDIA GPU runs, or the generic one for a GPU of a newer generation than this table.

The front end writes LLVM code and links NVIDIA's libdevice into it. A second run of the front end
optimises that code again and writes PTX of version 8.0, or of the first version that knows the
architecture. `ptxas` turns the PTX into a cubin. The image takes the cubin as `CUBN` and the PTX as
`PTX `, for a GPU the cubin does not fit. Kernel names are read from the `.entry` lines, and a source
without one starts no `ptxas`. A generic target starts none either: its image holds the PTX alone,
which the driver of the GPU compiles when a program loads it. With `-fsycl-device-line-tables` the
PTX names the line of each instruction and `ptxas` keeps it.

The target changes two things in that PTX, and neither changes a result:

- The last branch of a loop. `ptxas` unrolls a loop best when a true comparison leads back to its
  start, so "go back unless the numbers are equal" becomes "go back if they differ" where no other
  line reads that comparison's result. A loop that goes back while a number differs from zero
  compares it as a signed number.
- The size of a group. A kernel that fixes it leaves it as a comment in its body
  (`modules/device/target_nvptx/`), and the directive `.reqntid` is written before that body,
  because the front end does not.

Both tools come from the folder `nvidia_tools` names: `ptxas` in its `bin/` and `libdevice.10.bc` in
`nvvm/libdevice/`, as in a CUDA toolkit.

The module depends on `driver` for the interfaces `DeviceTarget` and `DeviceCompiler`, and on
`target_nvptx` and `target_contract` for the form of a generic name and the numbers of architectures.

The tests are in `tests/compiler/nvptx_target/`.
`docs/design/COMPILATION/NVIDIA_TOOLS.md` and `CODE_GENERATION.md` hold the design.
