# spec_headers

The headers at the paths the specification gives. `<sycl/sycl.hpp>` includes the headers of the
modules that declare the SYCL interface, and declares nothing itself.
The headers under `sycl/ext/` are the paths of the oneAPI extensions:

| Path | Extension |
| --- | --- |
| `<sycl/ext/oneapi/free_function_queries.hpp>` | The sub-group of the calling work-item, for a function without its item |
| `<sycl/ext/oneapi/group_local_memory.hpp>` | Local memory allocated inside a kernel |
| `<sycl/ext/oneapi/matrix/matrix.hpp>` | Matrices of a sub-group |
| `<sycl/ext/oneapi/experimental/enqueue_functions.hpp>` | Commands without an event |
| `<sycl/ext/oneapi/experimental/graph.hpp>` | Commands recorded into a graph and launched at once |
| `<sycl/ext/oneapi/bindless_images.hpp>` | Memory and semaphores shared with Vulkan, without the images |

`<sycl/sycl.hpp>` includes the properties a kernel states about itself and leaves out what only
these paths declare.

A header of an extension or a split header of revision 13 is added here as one more file that only
includes. Code inside this repository includes the header that declares a name, never this one; the
exception is `tests/umbrella/spec_headers/`, which tests the header as a user's program sees it.

The module depends on the modules whose headers it includes.
