# matrix

Matrices that the work-items of a sub-group hold together and multiply on the device's matrix units:
the oneAPI matrix extension, in `sycl::ext::oneapi::experimental::matrix`. A
program includes `<sycl/ext/oneapi/matrix/matrix.hpp>`.

| Header | Holds |
| --- | --- |
| `joint_matrix.hpp` | `joint_matrix`, a matrix spread over a sub-group; it cannot be copied |
| `joint_matrix_operations.hpp` | `joint_matrix_fill`, `joint_matrix_load`, `joint_matrix_mad` and `joint_matrix_store` |
| `joint_matrix_prefetch.hpp`, `prefetch_hints.hpp` | `joint_matrix_prefetch`, a hint no device acts on, and the properties it takes |
| `joint_matrix_load_checked.hpp` | Intel's load of a fragment that may reach past the edges of its matrix |
| `matrix_combinations.hpp`, `matrix_type.hpp` | `info::device::matrix_combinations`, the products a device computes |
| `use.hpp`, `layout.hpp` | What a matrix is in a product and how it lies in memory |
| `matrix_fragment.hpp` | `MatrixFragment`, a work-item's part of a matrix on a given target |

## What each device computes

| Device | Products |
| --- | --- |
| NVIDIA, compute capability 7.0 and later | Two factors of `half`, 16 by 16, by rows or by columns, into a sum of `float` |
| Every other device | None |

`matrix_combinations` lists this, and a program asks it before it launches a kernel with matrices.

- **On a target with matrix units** a `joint_matrix` of another element, shape or layout does not
  compile.
- **On a target without them** every `joint_matrix` compiles, so that one source can hold the
  kernels of several vendors, and an operation ends the kernel through the target's `refuse`
  (`target_contract`).

The extension's functions that apply a function to every element or copy a matrix, its annotated
pointers and its element types beside `half` and `float` are missing, so the extension's
feature-test macro is not defined.

The module depends on `atomics`, `current_target`, `devices`, `index_space`, `memory_spaces`,
`property_lists`, `status`, `target_contract` and `vector_types`. The library answers
`matrix_combinations` from the backend's `K_HALF_PRODUCT_EDGE` (`matrix_products`).

The tests are in `tests/extension/matrix/`.
