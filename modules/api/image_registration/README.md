# image_registration

`SushiSYCL/image_registration/image_registration.hpp` declares `ImageRegistration`, the object that
hands a source's device image to the runtime when the binary loads and takes it back when the binary
is unloaded. A program never names it: `sushisycl++` writes a header with one object per source that
has device code, and the host pass of the source includes that header first
(`docs/design/COMPILATION/README.md`).

The constructor and the destructor run while a binary loads and unloads, on Windows under the loader's
lock. They only change the runtime's table and call no driver.

A source whose device passes found no kernel has a registration with no bytes, which hands over
nothing. The bytes stay in the binary. An image the runtime cannot read, or has no memory to record, is logged
as one `ERROR` line, and launches of its kernels are refused.

The module depends on `version`, and its source on `kernel_registry`, `library_boundary`, `logging`,
`runtime_root` and `status`.

The tests are in `tests/api/image_registration/`.
