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

`runtime/graph` holds a backend-neutral graph: nodes of kernel, copy, set and empty kinds, and the
edges between them. Fills larger than 4 bytes enter as typed kernel nodes from
`direct/memory_commands` (RUNTIME). While a SYCL queue records, `extension/oneapi_graph` writes
directly into `runtime/graph`'s `Graph`: an in-order queue's nodes form a chain, and an
out-of-order queue's nodes take the explicit dependencies the program named, without routing
out-of-order queues through the direct interface's in-order `Recorder` (API, page DIRECT). A
recorded kernel object is copied into the graph's arena, because the program's copy is gone by the
time the graph runs.

`finalize` hands the graph to the context's `GraphCapability`, which builds the backend's
executable form. On `cuda` that is one native CUDA graph, built node by node with the driver's graph
calls and instantiated once, so a launch is one `cuGraphLaunch` on the queue's stream. On `host` it
is the graph's nodes in topological order, which the host stream runs as one command.

**No `host_task` inside graphs in v0.1.0.** None of the four consumers' graph-recording files
records a `host_task`. Recording a `host_task` into a graph is refused with `Status::Unsupported`
(`errc::invalid`) in v0.1.0, so every CUDA executable graph stays one `CUgraph` whose arena drops
when `build` returns. Open question 3 asks about host tasks in graphs, by partitioning the graph.

**No accessor and no external semaphore inside graphs in v0.1.0.** A graph launches many times,
while a buffer's order and transfers are worked out per submission (RUNTIME, page BUFFERS), and a
semaphore's value changes at every launch (EXTENSIONS, page EXTERNAL_RESOURCES). Recording either
throws `errc::invalid`. The program submits the semaphore wait and signal around the graph on the
same in-order queue, as sushiruntime plans to.

**An update keeps the topology.** The extension requires the new graph to match the executable
graph's nodes and edges. `update` walks both graphs in node order and updates each changed node in
place, with no re-instantiation: `cuGraphExecKernelNodeSetParams` for kernels (checking grid,
block, dynamic local memory bytes and kernel parameters), `cuGraphExecMemcpyNodeSetParams` for
copies (returning `Status::TopologyMismatch` if copy direction or memory space changed) and
`cuGraphExecMemsetNodeSetParams` for sets. New parameters take effect at the next launch, and a
launch already enqueued runs with the old ones
([graph management](https://docs.nvidia.com/cuda/cuda-driver-api/group__CUDA__GRAPH.html)).
On `host`, `update` first waits for the graph's launches in flight before rewriting the arena
payloads they read.

## Literature review

- **The extension**
  ([sycl_ext_oneapi_graph](https://github.com/intel/llvm/blob/sycl/sycl/doc/extensions/experimental/sycl_ext_oneapi_graph.asciidoc))
  defines recording and explicit building, finalisation, update and the two aspects. SushiSYCL
  implements the part sushiruntime uses, under the extension's own names and header, and defines its
  feature-test macro `SYCL_EXT_ONEAPI_GRAPH`.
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

`begin_recording(q)` switches the SYCL queue's submission target to the modifiable graph's builder
in `runtime/graph`. While recording is active, the queue issues nothing. `submit` appends a node,
copies the kernel object into the graph's arena, and returns an event that wraps that node's id.
On an in-order queue each node depends on the previous node; on an out-of-order queue each node
depends only on the events named in `depends_on`. An event of a recorded node can be a dependency
of another recorded node and of nothing else. `end_recording()` restores normal submission. When a
recorded kernel asks for scratch memory, as a reduction does (API), `ExecutableGraph` owns that
allocation instead of borrowing from a queue.

### Building on CUDA

`build` creates one `CUgraph`, adds a kernel node per kernel (its one parameter points into the
arena), a memcpy or memset node per copy and 1/2/4-byte set, and the edges, then instantiates it.
Larger fills have already entered as typed kernel nodes from `direct/memory_commands`. The driver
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
| 2 | Native CUDA graphs: build, launch and update in place | planned |

## Open questions

1. Does SushiSYCL need `dynamic_parameter`, the extension's per-argument update? sushiruntime
   updates whole graphs today; a consumer that updates one argument per run would make it worth
   adding.
2. Should the host backend run independent graph nodes at the same time? It runs them in
   topological order now, which is correct and leaves the pool partly idle on wide graphs.
3. Should graphs support recorded `host_task` nodes after v0.1.0? None of the four consumers
   records a `host_task` today; adding them later partitions a CUDA graph into DAG subgraphs joined
   by backend markers and retains host-task payloads in the executable graph's arena.
