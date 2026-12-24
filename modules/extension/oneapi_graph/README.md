# oneapi_graph

Commands recorded once and launched many times, by the names of the extension sycl_ext_oneapi_graph
in `sycl::ext::oneapi::experimental`. A program includes `<sycl/ext/oneapi/experimental/graph.hpp>`.

| Header | Holds |
| --- | --- |
| `command_graph.hpp` | `command_graph` in both states |
| `graph_macro.hpp` | `SUSHISYCL_EXT_GRAPH`, which `<sycl/sycl.hpp>` defines too |
| `graph_members.hpp` | `ext_oneapi_graph` of `queue` and `handler`, and `execute_graph` |
| `graph_properties.hpp` | `property::graph::updatable` and `property::node::depends_on` |
| `node.hpp` | `node`, which names a command of a graph |
| `graph_access.hpp`, `graph_share.hpp` | The exported functions behind them, and the shares of a program |

```cpp
namespace experimental = sycl::ext::oneapi::experimental;

experimental::command_graph graph{queue.get_context(), queue.get_device()};
const experimental::node first = graph.add(
    [&](sycl::handler& group)
    {
        group.parallel_for(range, scale);
    });
graph.add(
    [&](sycl::handler& group)
    {
        group.parallel_for(range, shift);
    },
    {experimental::property::node::depends_on(first)});

auto executable = graph.finalize({experimental::property::graph::updatable{}});
queue.ext_oneapi_graph(executable).wait();
```

`begin_recording(queue)` and `end_recording(queue)` record the commands a queue is given between
them. An in-order queue keeps its order; the commands of another queue wait for the events they name
and for its barriers.

## Which device runs a graph how

Graphs run on every device, so both `aspect::ext_oneapi_graph` and
`aspect::ext_oneapi_limited_graph` hold on every device. NVIDIA and AMD GPUs launch a native graph.
An Intel GPU gets a closed command list, where its driver can append one. The CPU, and an Intel
driver without that function, get the commands one by one.

## Launches and updates

Launches of one graph run one after the other, in whatever queues they are. `update` takes a graph
with the same kinds of nodes and the same edges, and the launches that follow run its commands.
Copies and fills are updated as kernels are, which the extension does not ask for.

| At the call | Throws |
| --- | --- |
| A host task, a command with accessors, a semaphore of another interface, a launch that uses `Cooperative` or `use_root_sync`, or a launch of a graph, recorded or added | `errc::invalid` |
| A barrier in `add` | `errc::invalid` |
| A dependency on an event that is no node of the graph, or a wait for one that is | `errc::invalid` |
| `queue::wait` while the queue records | `errc::invalid` |
| A queue of another device or context, or one another graph records | `errc::invalid` |
| `update` of a graph not made `updatable`, or with other nodes or edges | `errc::invalid` |

## Left out

The dynamic parameters and command groups, sub-graphs, edges added by hand, the questions to a node
and the properties of the specification not named above are missing, so `SYCL_EXT_ONEAPI_GRAPH` is
not defined.

The module depends on `devices`, `event_tickets`, `events`, `exceptions`, `properties`, `queues`,
`status` and `version`, and its source on `library_boundary`, `shared_graphs` and `shared_queue`.
The tests are in `tests/extension/oneapi_graph/`.
