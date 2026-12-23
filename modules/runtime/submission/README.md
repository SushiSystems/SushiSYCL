# submission

An internal module: the queue that gives commands to a backend's stream, and the marks that name a
point in its order.

| Header | Holds |
| --- | --- |
| `in_order_queue.hpp` | `InOrderQueue`, which gives each command to its stream before the call returns |
| `mark.hpp` | `Mark`, the point behind the commands a queue had when the mark was made |
| `command.hpp` | `Command`, what a type needs to be issued by a queue |
| `stream_commands.hpp` | The commands every stream knows: launch, copy, copy of rows, set |
| `failure_cell.hpp` | `FailureCell`, the first failure between two drains of a queue |

One thread at a time calls a queue, and one owner ends it. Any thread may wait for a mark, copy it or
drop it.

## Commands

A command is a type with `run(Stream&)` and `K_RUNS_AFTER_FAILURE`. The queue numbers it, runs it
unless an earlier command has failed, and keeps its failure. A new kind of command is a new type,
declared in the module it belongs to; the queue stays as it is. `modules/runtime/usm/` declares its
allocations and frees this way.

Issuing allocates nothing and takes no lock.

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
