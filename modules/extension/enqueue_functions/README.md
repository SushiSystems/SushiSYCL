# enqueue_functions

The free functions of the oneAPI extension of that name, which give a queue a command and return no
event. They are in `sycl::ext::oneapi::experimental`, and
`<sycl/ext/oneapi/experimental/enqueue_functions.hpp>` includes them all.

| Header | Holds |
| --- | --- |
| `submit.hpp` | `submit` and `submit_with_event`, for a command group |
| `kernel_functions.hpp` | `single_task`, `parallel_for`, `nd_launch` and `host_task` |
| `memory_functions.hpp` | `memcpy`, `copy`, `memset`, `fill`, `prefetch` and `mem_advise` |
| `barrier_functions.hpp` | `barrier` and `partial_barrier` |
| `launch_config.hpp` | `launch_config`, a range with the properties of a launch, of which there are none yet |

Each one except `submit_with_event` takes a queue or a handler first. Reductions stand behind the
kernel, while the member functions take them before it. The kernel's name may be left out.

An in-order queue makes no marker for a command nobody asks about, so a function here costs what the
member function costs without its event.

`SYCL_EXT_ONEAPI_ENQUEUE_FUNCTIONS` is not defined: the functions that launch a `sycl::kernel` are
missing.

The module depends on `events`, `index_space`, `property_lists` and `queues`. The tests are in
`tests/extension/enqueue_functions/`.
