# tests/foundation/device_image

- `test_image_writer.cpp`: the writer gives the bytes of the README's example, ends a payload with
  its zero byte, gives the same bytes for every order of its input, and refuses names and sizes the
  format cannot hold.
- `test_image_reader.cpp`: the reader returns the example and 200 random images as they were
  written, names a version it does not know, refuses every truncation and one broken rule per row,
  and returns no view outside 5,000 damaged images. The address sanitizer job of CI also sees a read
  outside them.
- `compile_image.cpp`: at compile time, a plugin can name its payload kinds as constants.

| Helper | Holds |
| --- | --- |
| `example_image.hpp` | The example of `modules/foundation/device_image/README.md`, as bytes and as values |
