# Buffers

A `sycl::buffer` owns data that commands name through accessors. From those names the runtime works
out which commands wait for which, and which memory needs a copy of the data. The SYCL types are in
API (Buffers and accessors). This page holds the runtime half, the module `runtime/buffers`.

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

## The choice

**Ruling: a command that uses no accessor pays one branch at most.** `submit` checks whether the
handler's list of accesses is empty. The kernel shortcuts of a queue take no accessor, so their
launch path has no such check, and a USM program runs as if buffers did not exist.

**Ruling: dependencies are found on the submitting thread, at submission.** Each buffer has a region
map: one entry per range of bytes, split where a sub-buffer starts or ends, holding the last write
and the reads since. A read waits for the last write, and a write also waits for those reads. The
entries name a command by its queue and sequence number, as a SYCL event does (API, Events). A
dependency inside one in-order queue is already met by the queue's order and records nothing. One
on another queue records a mark there. No scheduler thread and no process-wide lock exist.

**Ruling: a buffer has at most one copy per memory, and data moves only when a command needs it.**
The memories are the host's and each device context's; the `host` backend uses the host's. The
region map says which copies are current. A command that reads a region whose copy is stale gets a
transfer issued just before it on its own queue, and a write leaves its own copy as the only current
one. `no_init` skips the transfer. The host copy of a buffer made from a host pointer is that
memory itself, and a buffer over a `const` pointer gets a host copy of its own at the first write
that needs one. A device copy is allocated whole at its first use, so a sub-buffer is an offset into
it, and it stays until the buffer dies. The allocation runs in the queue's order where the context
offers `OrderedMemoryCapability` and the queue is not held, and as a plain allocation otherwise,
since the accessor needs the address at once. It enters the region map as the copy's first write, so
another queue waits for it. An allocation that finds no memory throws `errc::memory_allocation`;
v0.1.0 evicts nothing.

**Ruling: an accessor holds an address.** An accessor made with a handler asks the runtime for the
buffer's copy in that queue's memory and stores its address. The kernel object that captures it
stays trivially copyable, has one layout in both passes, and is launched like one that captured a
USM pointer. A placeholder accessor has no device yet, so it stores the address of the buffer's
record; each sub-buffer has a record of its own. `handler::require` pairs that record with the
device address, and the launch replaces the record's address in its copy of the kernel object. A
match needs two adjacent words, the record's address and the element count stored after it, so an
integer the kernel captured is not taken for an accessor. Only a command that required a
placeholder searches its kernel object.

**Ruling: two commands that share buffers are ordered alike on all of them.** Submission runs in
this order:

1. The command-group function runs. Accessors join the handler's list, and the kernel object is
   copied into the handler (API, The handler). No lock is held while the program's code runs.
2. `submit` takes the locks of the listed buffers, in the order of their serial numbers.
3. It reads the region maps and records a mark on each other queue it depends on, holding one
   queue's lock at a time.
4. It takes its own queue's lock, runs after those marks, issues the missing transfers and the
   command, and releases the lock.
5. It writes the command into the region maps and releases the buffers.

A second thread cannot come between two buffers of one command, so no pair of commands waits for
each other. No path takes a buffer's lock while it holds a queue's. A thread that holds a
`QueueLease` (API, page DIRECT) therefore uses no buffer until the lease ends, and a debug build
stops at the first use with `SY_VERIFY`.

## Host access

Constructing a `host_accessor` waits for the last write, and for the reads as well when it will
write, then copies the missing regions to the host. It enters the region map as a `HostPoint`
(RUNTIME, Marks). A conflicting command submitted while the accessor lives is held behind that mark,
and `submit` returns at once. The accessor's destructor reaches the point and issues what waited, as
the end of a host task does. On an in-order queue the later commands wait too; an out-of-order queue
gives them another lane. A thread that waits for such a command before it destroys its own accessor
waits forever, and the runtime does not detect it.

An accessor with `target::host_task` is an access from the host's memory: the task starts once the
data has arrived there.

## Release

A buffer made from a range alone returns from its destructor at once, and its copies are freed in
order behind the last command that used them, or join the deferred frees (RUNTIME, USM and memory
commands). A buffer with a host pointer or a final data target waits for its commands and copies
the regions a write accessor changed back to the host. A failure found there goes to the
asynchronous handler of the queue that ran the last write, as the specification asks.

## Explicit commands

`handler::copy`, `fill` and `update_host` are commands with accesses like any other. A
part of a two- or three-dimensional buffer is not one block of memory, so `Stream` has a strided
copy beside the plain one (BACKENDS). A fill of a part runs as `FillKernel<T>`.

## What it costs

| Command | Added to the USM launch path |
| --- | --- |
| Kernel launched by a queue shortcut | Nothing |
| Command group without an accessor | One branch |
| Command group with `n` accessors, dependencies on its own in-order queue | `n` locks taken without contention and `n` region lookups; no marker, and no allocation after the first use |
| Dependency on another queue | One marker and one stream wait per queue |
| Placeholder accessor in a kernel | A search of the kernel object, which the target limits to `K_MAX_KERNEL_PARAM_BYTES` |

None of it is measured yet. RUNTIME phase 5 runs one kernel over a USM pointer and over an accessor
and reports the difference.

## Tests

A small test drives the region map with random sequences of reads and writes over sub-buffers,
three queues and two memories, on a fake backend. The result must equal the same sequence run one
command at a time in submission order. Medium tests run buffers on the host device from several
threads. SYCL-CTS's buffer and accessor tests are part of FIRST_RELEASE, criterion 1.
