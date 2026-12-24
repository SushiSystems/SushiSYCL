# shared_queue

An internal module: the queue behind `sycl::queue`, shared by the threads and the events of a
program.

| Header | Holds |
| --- | --- |
| `shared_queue.hpp` | `SharedQueue`, which counts its shares and spreads commands over its lanes |
| `kept_queue.hpp` | `KeptQueue`, a share of a queue inside the library; a program holds a `QueueShare` of `modules/api/events/` |
| `given_command.hpp` | `GivenCommand`, the name of a command and a share of its queue |
| `queue_lane.hpp` | `QueueLane`, an in-order queue with the marks made for its events |
| `host_task_marks.hpp` | `HostTaskMarks`, the ends of the host tasks beside the lanes |
| `drainable.hpp` | `Drainable`, an object the device may still use when nobody holds it |
| `drain_state.hpp` | `DrainState`, whether the device has done with an object, still runs or waits for the host |
| `retired_objects.hpp` | `RetiredObjects`, where queues, graphs and buffers nobody holds finish |
| `requested_launch.hpp` | `kernel_launch_of()`, which turns a program's launch into one a backend takes |
| `empty_command.hpp` | `EmptyCommand`, which does nothing and names a point in the order |
| `command_times.hpp` | `CommandTimes`, when one command was given, began and ended |
| `mark_list.hpp` | `MarkList`, marks a command waits for beside the events it names |

## Lanes

An in-order queue has one lane, an out-of-order queue four. A command without dependencies takes the
next lane. A command with dependencies takes the lane of the newest one in its queue and starts
behind marks of the others, so a chain of commands stays in one lane and needs no marker.

A lane behind a host task that has not ended is held: its commands wait. A command that did not ask
for that takes another lane, and when all are held the queue adds one, which it keeps.

`issue_beside` puts a command into a lane beside those of an in-order queue, behind its dependencies
alone. A buffer brings data back from a device that way, so the host does not wait for the commands
the queue got since.

`QueueDevice::shares_host_memory` says whether the device works in the host's memory. The queue
makes no use of it; the buffers do.

`block_through` gives a command that every later one waits for, a barrier. The queue counts its
barriers, and a lane goes behind the last one before its next command, once. Commands behind a held
barrier share the lanes, because the barrier is all they wait for; a lane that waits for something
else besides is left to the commands that asked. A barrier waits for the commands it names or for
everything the queue has, host tasks included, and later host tasks wait for it. `issue_beside` does
not.

## Host tasks

`run_on_host` puts work behind the marks of its dependencies. In an in-order queue it runs behind
every command so far, and the lane goes on behind its end. In an out-of-order queue it takes no
lane: its ticket names it by the number of its submission, and `HostTaskMarks` finds the mark of its
end.

A lane keeps the mark behind its last command each time a host task comes to hold it. A wait for an
earlier command uses that mark, so it never waits for the host task.

`wait` and `wait_for_all` return `Status::SelfWait` in a host task that would wait for itself.

## Memory of kernels

Each lane has a `QueueScratch`, memory its kernels use one after the other. `issue_through` hands it
to the caller together with the lane's queue, under the lock of the queue, so no other thread can
put a kernel or a larger memory between the two.

## Recording

A queue may have a `QueueRecorder` (`modules/api/graph_recording/`), which gets its commands in
place of the device. Whoever gives the queue a command asks `recorder()` for it first; without one
that is an atomic read. A queue has one recorder at a time, and `last_recorder()` finds the one
before, so that an in-order queue can go on in the same graph.

A recorded command has not been given to the device. A wait for one, a command behind one and
`wait_for_all` while the queue records return `Status::GraphMisuse`. A queue made with
`QueueSettings::only_records` has no lane and opens no stream.

## Events

A command's name is its lane and its number there. No marker is recorded for it until somebody waits
for the command, asks for its state or puts a command of another lane or queue behind it. A lane
keeps its last 16 marks and uses the one at or behind the command that is asked for.

## Times

The marks of a queue created with `MarkerTiming::Timed` keep the time. Whoever gives it a command
creates a `CommandTimes`, which counts its shares, and notes two marks in it, one before the command
and one behind. A host task notes the clock before and after its work. The queue keeps no list of
them.

## Threads

One mutex guards a queue. Marks of other queues are taken before the queue's own lock, one lock at a
time, so two threads whose queues wait for each other's commands do not block each other. Waiting
for a mark holds no lock.

## Failures

`issue` returns the failure of the very command it was given, and the queue goes on. A failure found
later is kept: the commands behind it in its lane are skipped until `take_failures` hands it over,
once. Work of a host task that returns a failure counts the same way. A failure nobody has taken
when the queue ends is logged as one `ERROR` line.

## End

The last share of a queue hands it to `RetiredObjects`. A queue whose commands have ended is
destroyed at once; another one is destroyed when a later queue is made or ends. Letting go of a
queue blocks nobody. Whoever needs the memory of retired objects calls `collect_all()`, which waits
for those the device ends without the host. The list of the process is never destroyed, so the end
of the program waits for no queue: a program that needs its last commands waits for them itself.

The module depends on `backend_interface`, `commands`, `event_tickets`, `host_tasks`, `status`,
`submission` and `usm`, and its sources on `logging`.

The tests run on `modules/runtime/recording_backend/` and are in `tests/api/shared_queue/`.
