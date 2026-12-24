# tests/api/image_registration

- `test_image_registration.cpp`: an image the runtime can read leaves no log line, and bytes that are
  no image leave one. The kernels of a registered image are launched by the suites that also run on a
  GPU (`tests/README.md`), and `tests/runtime/kernel_registry/` holds the tests of an image that is
  taken back.
