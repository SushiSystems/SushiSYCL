# Graph

**Status:** Open — phases 2 to be verified
**About:** sycl_ext_oneapi_graph: recording and building command graphs and executing them as native backend graphs
**Modules:** `modules/runtime/graph/`, `modules/api/graph_recording/`, `modules/api/shared_graphs/`, `modules/extension/oneapi_graph/`

## Problem

sushiruntime's replay layer records a run of steps into a SYCL command graph once and launches it
again and again; its rows in the `graph_runtimes` comparison stand next to raw CUDA Graph, Taskflow
and Kokkos Graph. It reaches the graph through `<sycl/ext/oneapi/experimental/graph.hpp>`, which it
detects with `__has_include` (`SR_HAS_SYCL_GRAPH`), and it uses all of this:

- `command_graph<graph_state::modifiable>` and `command_graph<graph_state::executable>`;
- `begin_recording(queue)`, `end_recording(queue)`, and `add` with and without a command group and
  with `property::node::depends_on`;
- `finalize` with `property::graph::updatable`, and `update(modifiable_graph)` on the result;
- `queue.ext_oneapi_graph(executable)` and `execute_graph(queue, executable)`;
- the aspects `ext_oneapi_graph` and `ext_oneapi_limited_graph`.

A graph launch has to cost about what a native graph launch costs, or the replay layer loses the
reason it exists. Updating a graph's kernel arguments has to avoid rebuilding it, since the replay
layer updates between runs.

## Solution

`runtime/graph` holds one model of a graph for every backend: nodes with a kernel, a copy, a copy of
rows, a set or no work, and the edges between them. A node waits only for nodes that were there
before it, so no graph has a cycle and the order the nodes were added in is one they can run in.
`GraphStream` is a `Stream` that adds what it gets to a graph. A submission is therefore recorded by
the code that would otherwise give it to the device, and a new kind of command needs no second
description.

**Every device runs graphs.** `finalize` asks the device's context for a `GraphCapability`, which
builds the backend's own graph. A backend without one gets a `ReplayedGraph`, which gives the nodes
to the stream one by one at every launch. The program sees no difference but the time, so both
aspects hold on every device, and the runtime answers them (`ask_flag`) in place of the backend.

| Backend | A launch is | An update |
| --- | --- | --- |
| `cuda` | one `cuGraphLaunch` | sets the changed nodes in place |
| `hip` | one `hipGraphLaunch` | sets the changed nodes in place |
| `level_zero` | one append of a closed command list | needs a new graph |
| `host` | every node, in its order | reads the new nodes from then on |

**What cannot be recorded is refused.** Recording throws `errc::invalid` for each of these, with one
`ERROR` line that names it:

- a host task. None of the four consumers records one, and it would cut a native graph in two;
- a command with accessors. A buffer's order and transfers are worked out for each submission (API,
  page BUFFERS), while a graph is launched many times;
- a wait or a signal of a semaphore of another interface, whose value changes at every launch
  (EXTENSIONS, page EXTERNAL_RESOURCES). The program submits both around the graph on the same
  in-order queue, as sushiruntime plans to;
- a launch whose work-groups wait for each other, which takes calls no graph interface has;
- a launch of another graph, and a dependency on a command that is no node of this graph.

**An update keeps the topology.** The new graph has nodes of the same kinds behind the same nodes,
or `update` throws `errc::invalid` and nothing changes. Kernels, their arguments, ranges, addresses
and sizes may differ. The extension promises this for kernels alone; copies and fills are updated
too, since the native graphs can do it. An update changes the launches that follow. Launches given
before keep the commands they had.

## Literature review

- **The extension**
  ([sycl_ext_oneapi_graph](https://github.com/intel/llvm/blob/sycl/sycl/doc/extensions/experimental/sycl_ext_oneapi_graph.asciidoc))
  defines recording and explicit building, finalisation, update and the two aspects. SushiSYCL
  implements the part sushiruntime uses, under the extension's own names and header. Its macro
  `SYCL_EXT_ONEAPI_GRAPH` stays undefined while `dynamic_parameter`, dynamic command groups,
  sub-graphs, `make_edge` and the questions to a node are missing; `SUSHISYCL_EXT_GRAPH` is 1.
- **DPC++** builds a graph on Unified Runtime's command-buffer interface, which its CUDA and HIP
  adapters turn into native graphs and its Level Zero adapter into command lists. SushiSYCL calls
  the drivers directly.
- **CUDA graphs** ([programming guide](https://docs.nvidia.com/cuda/cuda-c-programming-guide/))
  separate the cost of describing work from the cost of launching it: instantiation validates and
  prepares the whole graph once, and each launch pays for one submission. The guide's executable
  graph update sets node parameters without instantiating again, which is what `update` needs.
- **HIP graphs** copy CUDA's interface.
  [HIP 6.2's source](https://github.com/ROCm/clr/tree/rocm-6.2.x/hipamd/src) builds the commands of
  a launch anew when the graph branches, and sends prepared packets when it is one chain. An update
  of a kernel node writes a new packet and leaves the arguments of earlier launches alone.
- **Level Zero command lists**
  ([specification](https://oneapi-src.github.io/level-zero-spec/level-zero/latest/core/PROG.html))
  are closed once and run many times, one run at a time for a list. Unified Runtime's second
  Level Zero adapter runs them inside an immediate list through
  `ZE_experimental_immediate_command_list_append`, as SushiSYCL does. Mutable command lists could
  update one in place.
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
| `GraphNode` | A command and the place of the list of nodes it waits for |
| `Graph` | The nodes in the order they were added, and those lists one behind the other |
| `ExecutableGraph` | A graph in the form a device launches: `launch(Stream)` and `update(Graph)` |
| `GraphCapability` | A backend's builder: `build(Graph)` returns an `ExecutableGraph` |
| `ReplayedGraph` | The `ExecutableGraph` of a backend without a builder |

A kernel node shares a `HeldLaunch`, which owns a copy of the kernel object, because the program's
copy is gone when the graph runs. Nobody changes a shared one, so a copy of a graph costs its nodes
and no kernel object.

### Recording

A queue that records has a `QueueRecorder` (`api/graph_recording`). The functions that give a
command to the device ask the queue for one first, and a queue without one pays an atomic read. The
recorder adds the commands of a submission to the graph and gives the program an event whose ticket
holds the graph's number and the node's. Such an event means something as a dependency of another
command of the same graph. Everything else a program does with it throws `errc::invalid`.

| Order | A new node waits for |
| --- | --- |
| `Chain`, of an in-order queue | the node before it, and what it names |
| `Free`, of an out-of-order queue | the last barrier, and what it names |
| `Explicit`, of `add` | what it names |

A barrier becomes an empty node. Behind everything, it waits for the nodes nobody waits for yet.
An in-order queue that ends its recording and records into the same graph again goes on behind its
last node.

`add` runs its command group on a queue of the graph's own, made to record only. That queue has no
stream, and its recorder never stops. A command group is thus read by one piece of code, whether it
is submitted, recorded or added.

### Memory that kernels borrow

A reduction needs memory. In a queue the kernels of a lane borrow the same memory one after the
other. The kernels of a graph may run at once, so `GraphScratch` allocates one block of device
memory per executable graph with a part for each kernel, clears the counters and writes the address
of its part into a copy of each kernel object. Launches of the graph follow each other and may share
it.

### Launches

`SharedExecutable` (`api/shared_graphs`) puts each launch behind the one before it, in whatever
queue that was, because neither a native graph nor the borrowed memory may be used twice at once. In
one in-order queue that order is there already and costs nothing. In another queue the launch names
the last one as a dependency.

An update first asks the `ExecutableGraph` to take the new commands in place. When it cannot, a new
one is built and the old one retires. That happens in four cases: the kernels borrow memory, a queue
still holds a launch behind a host task, the backend cannot update, or a copy changes between kinds
of memory. `UpdateOutcome` tells these cases apart from an update that failed half-way and from one
that took place. Commands the device refuses, such as more work-groups than one launch takes, come
back as a `Status`: a new object would refuse them too, so none is built and the graph stays as it
was.

A graph nobody holds goes to `RetiredObjects`, as a queue does (RUNTIME). It ends when its last
launch has, and letting go of it blocks nobody.

### NVIDIA and AMD

`GpuGraphs` of `gpu_driver` writes the runtime's graph as a `DriverGraph`, whose nodes are what the
drivers know: a launch in groups, a copy, a copy of rows, a set of 1, 2 or 4 bytes, or nothing. A
command the driver takes in parts, such as a copy of slices, becomes a chain of nodes. `NodeGraph`
then adds the nodes through `NodeGraphCalls` and instantiates the graph once. `cuda` and `hip` share
the calls for launches and implement those for copies and sets with their own structures.

An update compares the two driver graphs node by node and skips equal ones. It asks for every change
whether the driver can make it before it makes the first, so an update that needs a new graph leaves
the old one whole. A copy changes in place between the same kinds of memory; a copy of rows never
does. A failure after the first change breaks the graph, and a launch of it is refused.

### Intel

A graph is a regular command list, made to run in order and closed. `cuda` and `hip` may run
independent nodes at once; the list runs them one by one, as order between commands costs events
inside a list. A launch appends the closed list to the stream, an immediate list, through
`zeCommandListImmediateAppendCommandListsExp`. A list runs once at a time, so a graph keeps up to
four equal lists and takes the one that was launched longest ago; the host waits when all four are
under way. A driver without the extension offers no `GraphCapability`, and its graphs are replayed.

Level Zero 1.16 put `zeCommandListImmediateAppendCommandListsWithParameters` in the place of that
function. The experimental one is called, because drivers from before have it alone.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `runtime/graph` | runtime | The model, `GraphCapability`, `ExecutableGraph`, replay and borrowed memory |
| `api/graph_recording` | api | What a recorded command waits for |
| `api/shared_graphs` | api | Shares, the order of launches, updates and the end of a graph |
| `extension/oneapi_graph` | extension | The SYCL interface of the extension |

The members `ext_oneapi_graph` of `queue` and `handler` are declared in `api/queues` and defined in
the extension, so a program that uses no graph includes none of it. The native graphs are in
`modules/backend/` (BACKENDS).

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The graph model, recording, and replay on every device | verified |
| 2 | Native graphs on NVIDIA, AMD and Intel GPUs, updated in place where the driver can | built |

## Open questions

1. Does SushiSYCL need `dynamic_parameter`, the extension's per-argument update? sushiruntime
   updates whole graphs today; a consumer that updates one argument per run would make it worth
   adding.
2. Should the host backend run independent graph nodes at the same time? It runs them in the order
   they were added, which is correct and leaves the pool partly idle on wide graphs.
3. Should graphs support recorded `host_task` nodes after v0.1.0? None of the four consumers
   records one today; adding them later cuts a native graph into parts joined by marks.
4. Do Intel's mutable command lists update a kernel's arguments faster than a new list is made? An
   Intel machine is needed to measure it.
5. Is a graph with branches slower on HIP than a chain of the same nodes, as the source of HIP 6.2
   suggests? The integrated Radeon of the test machine can answer it, once its driver has HIP 6.
