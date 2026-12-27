# shared_buffer

An internal module: the data behind `sycl::buffer`, shared by the program, its commands and its host
accessors.

| Header | Holds |
| --- | --- |
| `shared_buffer.hpp` | `SharedBuffer`, which counts its shares, moves its data and knows its users |
| `region_map.hpp` | `RegionMap`, which copies of each byte are current and who uses them |
| `region_access.hpp`, `byte_range.hpp`, `memory_id.hpp` | What the map is asked with |
| `buffer_copies.hpp` | `BufferCopies`, at most one copy per memory |
| `final_data.hpp` | `FinalData`, the program's object that takes the data at the end |
| `access_user.hpp` | `AccessUser`, a command or an access of the host |
| `earlier_users.hpp` | `EarlierUsers`, whom a command waits for |
| `command_accesses.hpp` | `CommandAccesses`, the buffers of one command, locked while it is given |
| `host_access.hpp` | `HostAccess`, the time in which the host uses a buffer |
| `mutex_keeper.hpp`, `mutex_keepers.hpp` | `MutexKeeper`, whose thread holds a mutex of the program, and `MutexKeepers`, which finds it |
| `mutex_use.hpp` | `MutexUse`, the time in which such a mutex stays locked |
| `guarded_data.hpp` | `GuardedData`, what a keeper knows of a buffer |

## A command

1. `SharedBuffer::place` returns the address of the copy in the memory of a device, and allocates it
   the first time. An accessor needs it before the command exists.
2. `CommandAccesses::begin` locks the buffers of the command in the order of their addresses. Each
   buffer issues the transfers it needs, makes room in its map and names the earlier users.
3. The caller gives the command to the queue behind `dependencies()`.
4. `enter` notes the command in the maps, which cannot fail, and the end of the object unlocks the
   buffers. A command the queue refused is not entered.

The region map has no idea of queues. It asks a user two things: whether waiting for it covers an
earlier user, and whether it has ended. Its tests drive it with numbers.

## Transfers

A transfer to a device runs in the lane of the command that needs the data. A transfer from a device
goes to a lane beside the commands of the queue that wrote the data, behind the writer alone.
Between two devices the data goes by way of the host. Memory of the program that nobody may write is
a memory of its own, from which the host's copy is made at the first need.

## Threads

One mutex guards a buffer. A thread that holds the lock of a buffer may take that of a queue, never
the other way round. Letting go of a queue may run code of the program, so the users a command
replaces are let go of after the buffers are unlocked.

A buffer behind a mutex of the program has a `MutexKeeper`. A command and a `HostAccess` begin a
`MutexUse` before they lock a buffer, and it returns once the keeper's thread has the mutex. The
keeper takes its own lock before that of a buffer, so nobody calls it with a buffer locked. It waits
for the users, calls `hand_over`, which moves the data to the program, and unlocks the mutex.

## Memory

The copy on a device stays until the buffer ends. A buffer whose last share is gone goes to
`RetiredObjects` (`modules/api/shared_queue/`), which destroys it once its commands have ended: at
once, or when a later buffer comes or goes. When an allocation for a buffer finds no memory,
`collect_all()` waits for the commands of those buffers and the allocation is tried once more. It
leaves out a buffer whose commands wait for the host, which may be the calling thread. The list of
the process is never destroyed, so the end of a program waits for no buffer.

The rules behind this are in `docs/design/API/BUFFERS.md`.

## Recording

A command with accessors is refused with `Status::GraphMisuse` while its queue records into a graph:
its order and its transfers are worked out for one submission, and a graph is launched many times.

The module depends on `buffer_requests`, `event_tickets`, `shared_queue`, `status`, `submission` and
`usm`, and its sources on `backend_interface` and `logging`. The tests are in
`tests/api/shared_buffer/`.
