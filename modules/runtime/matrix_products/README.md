# matrix_products

The question a backend answers about the matrix units of its device. The module depends on
`device_info`.

`matrix_product_queries.hpp` declares `K_HALF_PRODUCT_EDGE`: how many rows and columns the fragments
of 16-bit numbers have that a sub-group multiplies into `float`. An NVIDIA GPU of compute capability
7.0 or later answers 16, every other GPU answers 0, and the host device does not know the question.
The answer is the `K_FRAGMENT_EDGE` of the target the device's kernels are compiled for
(`target_contract`).

The tests are in `tests/runtime/matrix_products/`.
