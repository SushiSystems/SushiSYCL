# Graph

**Status:** Open — phases 1, 2 to be verified
**About:** sycl_ext_oneapi_graph: recording and building command graphs and executing them as native backend graphs
**Modules:** none

## Problem

sushiruntime's replay layer records a run of steps into a SYCL command graph once and launches it
again and again; its rows in the `graph_runtimes` comparison stand next to raw CUDA Graph, Taskflow
and Kokkos Graph. It reaches the graph through `<sycl/ext/oneapi/experimental/graph.hpp>`, which it
detects with `__has_include` (`SR_HAS_SYCL_GRAPH`), and it uses all of this:

- `command_graph<graph_state::modifiable>` and `command_graph<graph_state::executable>`;
- `begin_recording(queue)` and `end_recording()`, and `add_node` with explicit dependencies;
- `finalize` with `property::graph::updatable`, and `update(modifiable_graph)` on the result;
- `queue.ext_oneapi_graph(executable)`;
- the aspects `ext_oneapi_graph` and `ext_oneapi_limited_graph`.

A graph launch has to cost about what a native graph launch costs, or the replay layer loses the
reason it exists. Updating a graph's kernel arguments has to avoid rebuilding it, since the replay
layer updates between runs.

## Solution

`runtime/graph` holds a backend-neutral graph: nodes of kernel, copy, set, fill, host task and
empty kinds, and the edges between them. The direct interface records into it through a `Recorder`
(API, page DIRECT). While a SYCL queue records, its submissions go to a `Recorder` instead of its
direct queue: an in-order queue's nodes form a chain, and an out-of-order queue's take the
dependencies the program named. A recorded kernel object is copied into
the graph's arena, because the program's copy is gone by the time the graph runs.

`finalize` hands the graph to the context's `GraphCapability`, which builds the backend's
executable form. On `cuda` that is a native CUDA graph, built node by node with the driver's graph
calls and instantiated once, so a launch is one `cuGraphLaunch` on the queue's stream. On `host` it
is the graph's nodes in topological order, which the host stream runs as one command.

**A host task splits a CUDA graph.** A CUDA host node forbids driver calls inside its callback,
while a SYCL host task may call anything. A host task node therefore ends one CUDA segment, and the
next segment starts after the task has run on the runtime thread, as it would on a queue. A graph
with no host task is one segment.

**An update keeps the topology.** The extension requires the new graph to match the executable
graph's nodes and edges. `update` walks both graphs in node order and sets each changed node's
parameters in place, `cuGraphExecKernelNodeSetParams` for a kernel, so no instantiation happens.
New parameters take effect at the next launch, and a launch already enqueued runs with the old
ones ([graph management](https://docs.nvidia.com/cuda/cuda-driver-api/group__CUDA__GRAPH.html)).
On `host` an update first waits for the graph's launches in flight, since they read the arena it
rewrites.

## Literature review

- **The extension** ([sycl_ext_oneapi_graph](https://github.com/intel/llvm/blob/sycl/sycl/doc/extensions/experimental/sycl_ext_oneapi_graph.asciidoc))
  defines recording and explicit building, finalisation, update and the two aspects. SushiSYCL
  implements the part sushiruntime uses, under the extension's own names and header, and defines
  its feature-test macro `SYCL_EXT_ONEAPI_GRAPH`.
- **DPC++** builds a graph on Unified Runtime's command-buffer interface, which its CUDA adapter
  turns into a CUDA graph. SushiSYCL builds the CUDA graph directly.
- **CUDA graphs** ([programming guide](https://docs.nvidia.com/cuda/cuda-c-programming-guide/))
  separate the cost of describing work from the cost of launching it: instantiation validates and
  prepares the whole graph once, and each launch pays for one submission. The guide's executable
  graph update sets node parameters without instantiating again, which is what `update` needs.
- **Taskflow** (Huang et al., IEEE TPDS 2022) and **Kokkos Graph** build CUDA graphs from their own
  task descriptions; sushiruntime measures both beside SYCL, and their rows are the numbers the
  replay layer is read against.
- **Stream capture** records a CUDA graph by watching stream calls. SushiSYCL records into its own
  model, for three reasons: it knows every node it records, the host backend needs the same model,
  and a capture cannot hold a SYCL host task.

## Design

### The model

| Type | Holds |
| --- | --- |
| `GraphNode` | The kind, the command in the form the queue issues it, and the indices of the nodes it depends on |
| `Graph` | The nodes in recording order, the edges, and the arena that owns recorded kernel objects |
| `GraphCapability` | The backend's builder: `build(Graph)` returns an `ExecutableGraph`; `update(ExecutableGraph, Graph)` sets changed node parameters |
| `ExecutableGraph` | The backend's executable form: `launch(Stream)` |

`GraphCapability` is a capability interface of `runtime/backend_interface`'s kind, declared here, so
a backend without graphs leaves it out and the device reports neither graph aspect.

### Recording

`begin_recording(q)` points the SYCL queue at a `Recorder` over the graph. While it is set, the
queue issues nothing. `submit` hands the command to the recorder, which appends a node and copies
the kernel object into the graph's arena, and returns an event that wraps the recorder's mark, the
id of that node. An event of a recorded node can be a dependency of another recorded node and of
nothing else. `end_recording()` points the queue back at its direct queue.

### Building on CUDA

`build` creates a `CUgraph`, adds a kernel node per kernel (its one parameter points into the
arena), a memcpy or memset node per copy and set, and the edges, then instantiates it. A fill whose
pattern the driver cannot set becomes a kernel node running the runtime's fill kernel. The driver
copies a kernel node's parameters when the node is added, so a CUDA executable graph needs the arena
only until `build` returns. The host backend's executable graph runs its commands from the arena,
which therefore lives as long as that graph.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `runtime/graph` | runtime | The graph model and its node-appending interface, `GraphCapability` and `ExecutableGraph`, in `SushiSYCL::Runtime` |
| `extension/oneapi_graph` | extension | The SYCL interface of the extension and its header path |

The direct interface's `Recorder`, `Graph` and `Executable` are `direct/recording` (API).

The `cuda` and `host` implementations of `GraphCapability` live in their plugins (BACKENDS).

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The graph model and recording, with the host plugin's executable graph | planned |
| 2 | Native CUDA graphs: build, launch, update in place and host-task segments | planned |

## Open questions

1. Does SushiSYCL need `dynamic_parameter`, the extension's per-argument update? sushiruntime
   updates whole graphs today; a consumer that updates one argument per run would make it worth
   adding.
2. Should the host backend run independent graph nodes at the same time? It runs them in
   topological order now, which is correct and leaves the pool partly idle on wide graphs.
