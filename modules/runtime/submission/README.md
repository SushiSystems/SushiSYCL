# submission

An internal module: the queue that gives commands to a backend's stream, and the marks that name a
point in its order or one the host reaches.

| Header | Holds |
| --- | --- |
| `in_order_queue.hpp` | `InOrderQueue`, which gives each command to its stream before the call returns, or once the host has reached the point before it |
| `mark.hpp` | `Mark`, the point behind the commands a queue had when the mark was made |
| `host_point.hpp` | `HostPoint`, a point its owner reaches |
| `owed_point.hpp` | `OwedPoint`, the scope in which a thread refuses to wait for a point it reaches itself |
| `issue_waiter.hpp` | `IssueWaiter`, what goes on once a point is issued |
| `held_commands.hpp` | `HeldCommands`, the commands of a queue behind a point the host has yet to reach |
| `held_launch.hpp` | `HeldLaunch`, a launch that owns its kernel object |
| `command.hpp` | `Command`, what a type needs to be issued by a queue; `HoldableCommand`, what it needs to be given later |
| `stream_commands.hpp` | The commands every stream knows: launch, copy, copy of rows, set |
| `failure_cell.hpp` | `FailureCell`, the first failure between two drains of a queue |

One thread at a time calls a queue, and one owner ends it. Any thread may wait for a mark, copy it or
drop it.

## Commands

A command is a type with `run(Stream&)` and `K_RUNS_AFTER_FAILURE`. The queue numbers it, runs it
unless an earlier command has failed, and keeps its failure. A new kind of command is a new type,
declared in the module it belongs to; the queue stays as it is. `modules/runtime/usm/` declares its
allocations and frees this way. `held()` returns a command that owns what it needs, for a queue that
gives it later.

Issuing allocates nothing and takes no lock while nothing is held.

## Marks

`mark()` records a backend marker, and no command records one by itself. The queue keeps the marker
and records it again after the last copy of the mark is gone and its point is reached.

A mark knows the pool its marker came from and the pool's count of ended commands, and nothing of
the queue. A queue ends only after its commands have, so a mark that is left then answers at once,
also with a failure the queue found at its end. The context outlives both.

`settle()` reports whether every command has ended, without waiting, and keeps a failure it finds for
the next `finish()`.

`after(mark)` puts the stream behind a mark of another queue and returns at once. The calling thread
waits itself for a mark of another backend, and when the stream refuses, which logs one `WARN` line.

## Points of the host

A point is issued first and reached later. A mark of a stream is issued when it is recorded. The
mark of a `HostPoint` is issued and reached in one moment, when its owner calls `reach()` or ends.

A queue put behind a mark that is not issued holds what follows: commands join a list, and so do its
own marks, which are issued in their turn. The thread that reaches the point gives the list to the
stream, up to the next point the host has yet to reach. `issue_now()` passes the list, for commands
that the held ones know nothing of.

A thread opens an `OwedPoint` while it runs what comes before a point. In that scope a wait for
anything behind the point returns `Status::SelfWait` at once. The wait finds that out by walking
back from its mark, and only when the mark is not issued.

## Failures

A queue keeps its first failure until `finish()` returns it, and skips the commands in between except
those that must run. A mark reports a failure only when a command before its point may be the cause.
A failure that broke the device is returned by every later `finish()` too.

A queue put behind a mark takes over a failure from before that mark: at once when it is known, and
at its own next `finish()` when the other queue finds it later. Its marks report it only from then
on.

The rules and their reasons are in `docs/design/RUNTIME/README.md`, sections "Marks" and "Failures".

The module depends on `backend_interface`, `status` and `logging`.

The tests are in `tests/runtime/submission/`; `tests/backend/host/` runs the queue over a real
backend.
