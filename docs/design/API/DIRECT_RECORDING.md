# Direct recording

The graph half of the direct interface (page [DIRECT](DIRECT.md)), in `direct/recording`, over the
model of `runtime/graph` (GRAPH).

A graph is a function recorded once:

```cpp
auto step = [&](Recorder& recorder, float dt)
{
    launch(recorder, Range{n}, Integrate{state.span(), dt});
    copy(recorder, state, snapshot);
};
Graph graph{queue.device(), step, 0.01f};
Executable executable{graph};
run(queue, executable);
Status updated = executable.update(Graph{queue.device(), step, 0.02f});
```

`Graph{device, function, arguments...}` calls the function once with a `Recorder`, which takes the
same command functions a queue takes and appends them to the model of `runtime/graph`.
`Executable{graph}` builds the backend's graph (GRAPH), and an `Executable` that failed to build
carries the failure, which `run` hands to the queue. `run(queue, executable)` is a command like any
other, and it verifies that the queue's device is the graph's. Arrays are made on queues, never on a
recorder; a graph names arrays made before it, and they live as long as its executables.

A `Recorder` records in order. `recorder.mark()` returns the id of the node recorded last.
`recorder.branch()` returns a second lane that starts after what was recorded so far, and
`recorder.after(lane.mark())` joins it back, with marks of the same shape a queue uses. The nodes
are numbered in recording order across all lanes.

`update` takes a graph recorded from the same function and walks both in that order. It returns
`Status::TopologyMismatch` when a node's kind, an edge or the lanes differ, which happens when the
function's control flow differs between the two recordings. Otherwise it sets the changed nodes'
parameters in place. An update costs one recording and one comparison on the host, then one driver
call per changed node; on `host` it also waits for the graph's launches in flight (GRAPH).
