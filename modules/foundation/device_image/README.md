# device_image

An internal module: the compiler driver writes device images with it and the runtime reads them,
and no consumer includes its headers. A device image is the device code of one compiled source. The
driver embeds it in the source's object, and the binary registers it with the runtime when it loads
(`docs/design/COMPILATION/README.md`).

- `SushiSYCL/device_image/image.hpp`: `Image`, the targets of a source with their kernel names and
  payloads, `K_FORMAT_VERSION` and `K_IMAGE_ALIGNMENT`.
- `SushiSYCL/device_image/image_writer.hpp`: `write_image()`, which orders the names, writes the
  current version and gives the same bytes for every order of its input.
- `SushiSYCL/device_image/image_reader.hpp`: `read_image()`, which checks every field before it uses
  it and returns views into the bytes it was given. It reads each version of the table below.

The module depends on the standard library alone and builds as a static library, so the runtime
takes the reader and leaves the writer out.

## Format version 1

An image is a sequence of 4-byte fields followed by names and payloads. A number is an unsigned
32-bit integer with its lowest byte first, whatever the machine. Offsets count from the first byte of
the image, and sizes are in bytes.

| Part | Fields | Count |
| --- | --- | --- |
| Header | The characters `SYIM`; the format version; the flags; the target count | 1 |
| Target record | Name offset; name size; kernel count; payload count | One per target |
| Kernel record | Name offset; name size | After its target's record, one per kernel |
| Payload record | Kind, four characters; offset; size | After the target's kernels, one per payload |
| Names | The characters of every name, without a separator | |
| Payloads | The bytes of every payload | |

Six rules hold for every image, and the reader refuses one that breaks any of them:

- Bit 0 of the flags says that the device code assumes every id and range fits in `int`. The other
  bits are 0.
- No name is empty, and the names of the targets, and of the kernels of one target, ascend in byte
  order without a repeat.
- Every name and payload lies inside the image.
- A payload starts at a multiple of 16 bytes, so that a driver can read an ELF file in place. The
  memory that holds the image is aligned to 16 bytes as well.
- A zero byte that its size does not count follows each payload, since the CUDA driver takes PTX as a
  string that ends with one.
- The size of the image is a multiple of 16 bytes.

A kind belongs to the plugin that runs the target: the reader hands it over and never interprets
it. An image is smaller than 4 GiB, and the writer refuses a larger one.

### An example

One kernel, `_ZTS4Fill`, compiled for `nvidia_gpu_sm_86`, with the three bytes `abc` in place of its
PTX:

| Offset | Bytes | Meaning |
| --- | --- | --- |
| 0 | `SYIM` | The magic |
| 4 | 1 | Format version |
| 8 | 1 | Flags: ids fit in `int` |
| 12 | 1 | One target |
| 16 | 52, 16, 1, 1 | Target: name at 52, 16 characters, one kernel, one payload |
| 32 | 68, 9 | Kernel: name at 68, 9 characters |
| 40 | `PTX `, 80, 3 | Payload: kind, at 80, 3 bytes |
| 52 | `nvidia_gpu_sm_86` | Name of the target |
| 68 | `_ZTS4Fill` | Name of the kernel |
| 77 | 3 zero bytes | Up to the next multiple of 16 |
| 80 | `abc` | The payload |
| 83 | 13 zero bytes | The payload's zero byte, then up to the next multiple of 16 |

### Versions

| Version | The reader | Difference from the current one |
| --- | --- | --- |
| 1 | Reads it | The current version |
| Any other | Refuses it with `UnsupportedVersion` and names it in `format_version` | |

The tests are in `tests/foundation/device_image/`.
