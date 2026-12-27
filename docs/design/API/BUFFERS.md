# Buffers

A `sycl::buffer` owns data that commands name through accessors. From those names the library works
out which commands wait for which, and which memory needs a copy of the data. This page holds the
rules, the order of the locks and the costs. The SYCL types are in `api/buffers` and
`api/accessors`; the rules are carried out by `api/shared_buffer`, inside the library.

## Literature review

- **The specification**
  ([revision 13](https://registry.khronos.org/SYCL/specs/sycl-2020/html/sycl-2020.html), the memory
  model and the buffer class). Two accessors of one buffer overlap unless they go to sub-buffers
  that do not overlap, and overlap orders command groups. Constructing a host accessor blocks until
  its data is on the host, and the accessor holds back every conflicting command while it lives.
  The destructor of a buffer made from a range alone "does not need to block". The destructor of
  one made from a host pointer waits for all work on the buffer and copies the contents back. A
  queue shortcut that launches a kernel takes no accessor.
- **DPC++** keeps a graph of commands and takes `Scheduler::MGraphLock`, one lock for the process,
  for every command that names an accessor (sushiruntime,
  `docs/design/GRAPH_REPLAY/SUBMIT_FUNNEL.md`). SushiSYCL locks the buffers a command names.
- **AdaptiveCpp** gives an accessor captured before its data has an address a 128-bit identifier,
  and replaces the identifier inside the kernel object at launch
  ([embedded_pointer.hpp](https://github.com/AdaptiveCpp/AdaptiveCpp/blob/develop/include/hipSYCL/glue/embedded_pointer.hpp)).
  SushiSYCL does the same for placeholder accessors alone, since every other accessor knows its
  address when it is made.
- **`property::buffer::use_mutex`.** The specification asks that the runtime hold the mutex while the
  data is in use, and that the memory of the program have the contents of the buffer once it lets go.
  [DPC++](https://github.com/intel/llvm/blob/sycl/sycl/include/sycl/properties/buffer_properties.hpp)
  stores the mutex and returns it; its buffer sources never lock it.
  [AdaptiveCpp](https://github.com/AdaptiveCpp/AdaptiveCpp/blob/develop/include/hipSYCL/sycl/buffer.hpp)
  declares the property, and its buffer does not read it. SushiSYCL carries out both sentences.

## The choice

**Ruling: a command that uses no accessor pays one branch at most.** `submit` checks whether the
handler's list of accesses is empty. The kernel shortcuts of a queue take no accessor, so their
launch path has no such check, and a USM program runs as if buffers did not exist.

**Ruling: dependencies are found on the submitting thread, at submission.** Each buffer has a region
map: one entry per range of bytes, cut where an access begins or ends. An entry lists the memories
whose copy is current, each with the command that made it so, and the readers since the last write.
A reader waits for the copy in its memory to arrive, and a writer also waits for the readers. The
entries name a command by its queue and ticket, as a SYCL event does (README, Events), and hold a
share of the queue. A command that is behind an earlier one in the same lane takes its place in the
map, so a loop over one buffer keeps a map of constant size. No scheduler thread and no process-wide
lock exist; the one thread a buffer may bring is that of its mutex, below.

**Ruling: a buffer has at most one copy per memory, and data moves only when a command needs it.**
The memories are the host's, each device context's and, for a buffer over a `const` pointer, the
program's, which nobody writes. A device that works in the host's memory, as the `host` backend
does, uses the host's copy. A command that reads bytes its memory lacks gets a transfer first, and a
write leaves its own copy as the only current one. `no_init` over all elements skips the transfer.
Bytes nobody has written are current nowhere and never move. The host copy of a buffer made from a
host pointer is that memory itself. A device copy is allocated whole at its first use, so a
sub-buffer is an offset into it, and it stays until the buffer dies.

**Ruling: a transfer from a device keeps out of the order of its queue.** The writer's queue carries
it in a lane beside its commands, behind the writer alone, so the host gets its data without waiting
for the kernels that came later. A transfer to a device runs in the lane of the command that needs
it. Data that only another device holds goes by way of the host: a copy between two devices is a
backend's business, and none has it yet.

**Ruling: an accessor holds an address.** An accessor made with a handler asks the library for the
buffer's copy in that queue's memory and stores its address. The kernel object that captures it
stays trivially copyable, has one layout in both passes, and is launched like one that captured a
USM pointer. A placeholder accessor has no device yet, so it stores the address of a stand-in twice,
where its data and its command will be; a sub-buffer has stand-ins of its own. `handler::require`
pairs the stand-in with the device address, and the launch replaces both words in its copy of the
kernel object. A match needs two adjacent equal words, so an integer the kernel captured is not
taken for an accessor. Only a command that required a placeholder searches its kernel object. A
placeholder that the object holds behind a pointer, in a `std::function` or a vector, is not found.

**Ruling: two commands that share buffers are ordered alike on all of them.** Submission runs in
this order:

1. The command-group function runs. Accessors join the handler's list, and the kernel object is
   copied into the handler (README, The handler). No lock is held while the program's code runs,
   but for the allocation of a host copy by the program's allocator, under the lock of its buffer.
2. `submit` takes the locks of the listed buffers, in the order of their addresses.
3. It reads the region maps, gives the missing transfers and collects those the command waits for.
4. The queue records marks on the other queues, one lock at a time, then takes its own lock and
   issues the command behind them.
5. `submit` writes the command into the region maps and releases the buffers. The room for that was
   made in step 3, so a command that was given is always written down.

A second thread cannot come between two buffers of one command, so no pair of commands waits for
each other. No path takes a buffer's lock while it holds a queue's.

## Host access

Constructing a `host_accessor` waits for the last write, and for the reads as well when it will
write, then for the transfer of the missing bytes. It enters the region map as two `HostPoint`s
(RUNTIME, Marks): one is reached when the data is there, the other at the end of the accessor. A
conflicting command submitted while the accessor lives is held behind the second, and `submit`
returns at once. The accessor's destructor reaches that point and issues what waited, as the end of
a host task does. On an in-order queue the later commands wait too; an out-of-order queue gives them
another lane. Two host accessors never wait for each other, even when both write: the program sees
to its own threads. A thread that waits for a held command before it destroys its own accessor waits
forever, and the library does not detect it.

An accessor with `target::host_task` is an access from the host's memory: the task starts once the
data has arrived there. A host accessor made inside a host task throws `errc::invalid` when its data
comes from that task.

## A mutex of the program

`property::buffer::use_mutex` lets a program use the memory it made a buffer over while the buffer
lives. A thread that locks the mutex finds the data of the buffer there and may change it, and the
next command sees the change.

**Ruling: one thread per mutex locks and unlocks it.** C++ wants both from the same thread, and a
command ends on no thread of the program. So a `MutexKeeper` owns a thread, and buffers with the
same mutex share the keeper. It is no thread of the host tasks: a program may hold its mutex for
long, and a pool with a limit would run dry. A program without the property starts no such thread,
and each buffer of a command costs it the test of a null pointer.

**Ruling: a use begins before the locks of the buffers.** `submit` and the constructor of a
`host_accessor` wait until the keeper has the mutex, so a program that locks it after `submit`
finds what the command wrote. The use of a command ends when the regions know the command, that of a
host accessor with the accessor. When no use lasts, the keeper waits for all users of its buffers.
If none came meanwhile, it brings the data to the memory of the program and unlocks.

**Ruling: the program's time counts as an access of the host that writes every byte.** The library
cannot see what the program changes, so no copy on a device stays current. The next command on a
device pays for a transfer to it. Commands that follow each other without a gap keep the mutex locked
and move nothing.

The end of such a buffer waits for its commands and for the mutex, unless nobody has used the buffer
since its data was handed over. The keeper leaves the mutex alone once the last buffer and the
last accessor behind it are gone. A thread that holds the mutex and uses the buffer waits forever, as
it would for any mutex it holds itself. A program that needs two such mutexes at once takes them
with `std::scoped_lock`, since the library locks those of one command in an order it does not
promise.

## Release

A buffer made from a range alone returns from its destructor at once. When its last share is gone it
is destroyed if its commands have ended, and otherwise joins the list of retired buffers, which
later buffers go through. The list is the class that keeps retired queues and graphs too. An allocation for a buffer that finds no memory waits for the commands of
the retired buffers, frees them and tries once more, then throws `errc::memory_allocation`. It skips
a buffer that waits for the host, since the host may be waiting for this very thread. A USM
allocation does not go through that list. v0.1.0 evicts no copy of a buffer that lives.

A buffer over memory of the program waits for its commands, and one with a destination for its data
waits for the last writes and copies them out, if a command or the host wrote the buffer. A failure
of a transfer is kept by the queue that carried it and goes to that queue's asynchronous handler.

## Explicit commands

`handler::copy`, `fill` and `update_host` are commands with accesses like any other. The bytes of
each side are rows with gaps between them, and rows without a gap are joined first. When both sides
have the same rows, one strided copy moves them (BACKENDS); otherwise the command is one plain copy
per stretch, all in one lane. A side may also be a pointer or a `std::shared_ptr`, whose share a
host task behind the copy gives back. A fill of elements that lie side by side is the fill of USM,
and any other one runs a small kernel.

## What it costs

| Command | Added to the USM launch path |
| --- | --- |
| Kernel launched by a queue shortcut | Nothing |
| Command group without an accessor | One branch |
| Command group with `n` accessors, dependencies on its own in-order queue | `n` locks taken without contention, `n` region lookups and the allocations of its lists; no marker |
| Dependency on another queue | One marker and one stream wait per queue |
| Buffer with a mutex | A hand-over to the keeper's thread when the mutex was free, and a transfer each way around the program's time |
| Placeholder accessor in a kernel | A search of the kernel object, which the target limits to `K_MAX_KERNEL_PARAM_BYTES` |

None of it is measured yet; the launch benchmark (DIRECT) launches the same command group over a USM
pointer and over an accessor.

## Tests

A small test drives the region map with random sequences of reads and writes over parts of a buffer
by users in several lanes and memories, and checks after each step that every reader waits for the
last writer and finds current bytes. A medium test moves random numbers of one buffer between two
devices with a memory of their own and the host, from one thread and from four, and compares all of
them with a sequential run. Kernels, host tasks, copies of random blocks and threads run on the host
device in C++17 and C++26. SYCL-CTS's buffer and accessor tests are part of FIRST_RELEASE,
criterion 1.
