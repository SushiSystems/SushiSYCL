# spec_headers

The headers at the paths the specification gives. `<sycl/sycl.hpp>` includes the headers of the
modules that declare the SYCL interface, and declares nothing itself.
`<sycl/ext/oneapi/group_local_memory.hpp>` and `<sycl/ext/oneapi/matrix/matrix.hpp>` are the paths of
the oneAPI extensions for local memory and for matrices.

A header of an extension or a split header of revision 13 is added here as one more file that only
includes. Code inside this repository includes the header that declares a name, never this one; the
exception is `tests/umbrella/spec_headers/`, which tests the header as a user's program sees it.

The module depends on the modules whose headers it includes.
