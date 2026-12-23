# memory_commands

`fill(commands, destination, value, count)`, which writes one value to `count` elements.

A value of one, two or four bytes becomes a set command of the backend, so it needs no kernel and
works in a source any compiler compiles. A larger value is written by a kernel, and its source is
compiled by `sushisycl++` with `-fsycl`.

`set_element_of(value)` gives the element a backend's set command takes. It reads the value byte by
byte, because `std::memcpy` would bring a header outside the header budget.

The module depends on `commands`, `launch`, `launch_shapes` and `status`.
