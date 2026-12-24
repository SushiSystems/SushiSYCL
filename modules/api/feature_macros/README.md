# feature_macros

The macros a program asks which SYCL it is compiled with.

| Macro | Value |
| --- | --- |
| `SYCL_LANGUAGE_VERSION` | `202012L`, the value the specification gives for SYCL 2020 |
| `SYCL_IMPLEMENTATION_SUSHISYCL` | 1 |
| `SUSHISYCL_VERSION_MAJOR`, `_MINOR`, `_PATCH` | The version of the library |
| `SUSHISYCL_COMPILES_KERNELS` | 1 in a source compiled with `-fsycl`, else 0; `front_end.hpp` of `kernel_entry` defines it |

A library whose header holds kernels reads `SUSHISYCL_COMPILES_KERNELS` to refuse, with a line of its
own, a source that was not compiled for SYCL.

No macro of another implementation is defined, because code behind one uses that implementation's
internals.

The header includes `front_end.hpp` of `kernel_entry` first: clang defines `SYCL_LANGUAGE_VERSION`
itself in SYCL mode, and `front_end.hpp` reads that before this header defines it for other compilers.

The module depends on `kernel_entry`.
