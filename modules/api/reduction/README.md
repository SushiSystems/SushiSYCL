# reduction

`sycl::reduction` and `sycl::reducer`: kernels that combine a value of every item into a variable.

| Header | Holds |
| --- | --- |
| `reduction.hpp` | `sycl::reduction()`, over a USM pointer, with or without an identity |
| `buffer_reduction.hpp` | `sycl::reduction()`, over a buffer of one element |
| `span_reduction.hpp` | `sycl::reduction()`, over the variables a `sycl::span` of a fixed extent shows |
| `reduction_properties.hpp` | `property::reduction::initialize_to_identity` |
| `starts_from_identity.hpp` | `starts_from_identity()`, which reads that property |
| `reducer.hpp` | `sycl::reducer`, with `combine()`, `identity()` and the operators |
| `array_reducer.hpp` | The `sycl::reducer` of an array, whose `operator[]` gives that of one variable |
| `identity_source.hpp` | `KnownIdentity`, `GivenIdentity` and `NoIdentity`, and `DefaultIdentity`, the one for an operator without a word of the program |
| `partial_value.hpp` | `SeededPartial` and `OptionalPartial`, what some work-items have combined so far |
| `array_partial.hpp` | `ArrayPartial`, one of them for each variable of an array |
| `reduction_term.hpp` | `ReductionTerm`, one reduction; the object `sycl::reduction` returns |
| `array_reduction_term.hpp` | `ArrayReductionTerm`, one reduction over an array |
| `term_pack.hpp` | `TermPack`, the reductions of one kernel, treated as one |
| `reduction_arguments.hpp` | What tells the reductions of a `parallel_for` from its kernel |
| `range_slice.hpp` | `RangeSlice`, the places of a range one work-item visits |
| `group_partial.hpp` | `group_partial()`, which brings the partial values of one group together |
| `group_total.hpp` | `GroupTotal`, which brings the partial values of all groups to the variables |
| `reduction_kernels.hpp` | `RangeReduction` and `NdRangeReduction`, the kernels that are launched |
| `launch_reductions.hpp` | `launch_reductions()`, for a `range` and an `nd_range` |

`sycl::queue` and `sycl::handler` take the reductions between the extent and the kernel. The kernel
gets a reducer for each of them behind its item:

```cpp
queue.parallel_for(sycl::range<1>(count), sycl::reduction(sum, sycl::plus<>()),
                   sycl::reduction(largest, sycl::maximum<>()),
                   [=](sycl::id<1> index, auto& total, auto& most)
                   {
                       total += data[index];
                       most.combine(data[index]);
                   });
```

## One launch

A kernel with reductions is one launch, whatever its types and operators are. Over a `range`, the
device says how large and how many the groups are that keep it busy. The groups share the range in
consecutive parts, and the work-items of a group take turns within a part. Over an `nd_range` the
groups are those of the program.

Each work-item combines into partial values of its own. The work-items of a group combine theirs
with the group's reduction, and the groups meet in the tree of `modules/direct/combining_tree/`, in
memory the queue lends (`KernelScratch`). The last group writes the variables. No other work-item
touches them, so a variable may be in host, device or shared memory.

The values are combined in the order of the groups. On one device, a reduction over the same range
gives the same bits in every run.

## Identities

Without an identity a partial value says whether it holds anything, so any associative operator
works. `initialize_to_identity` then throws `errc::invalid`. An empty range runs no kernel of the
program and still finishes the reductions: a variable that starts from its identity gets it.

## Buffers

A reduction over a buffer takes its element as an accessor would and goes on with its address. It
needs the old value unless it starts from its identity. A buffer of another size throws
`errc::invalid`.

## Arrays

A reduction over a `sycl::span<T, N>` is `N` reductions, and its reducer gives that of a variable by
its index:

```cpp
queue.parallel_for(sycl::range<1>(count),
                   sycl::reduction(sycl::span<int, 64>(bins, 64), sycl::plus<>()),
                   [=](sycl::id<1> index, auto& counts)
                   {
                       ++counts[data[index] % 64];
                   });
```

Each work-item holds `N` partial values in its private memory, and the groups meet with `N` values
each, so the memory of a kernel grows with `N` times its work-items. A kernel over thousands of
variables adds to them with `sycl::atomic_ref`. A group exchanges at most 256 bytes at once, as
every sub-group takes as many of the local memory: 8 KiB on an NVIDIA or AMD GPU, 32 KiB on an Intel
one. A longer array is exchanged in parts of that size, with two barriers for each.

The module depends on `buffers`, `combining_tree`, `commands`, `current_target`, `device_copyable`,
`exceptions`, `group_algorithms`, `index_space`, `item_shapes`, `launch_options`, `launch_shapes`,
`properties`, `span`, `target_contract` and `work_groups`.

The tests are in `tests/api/reduction/`; `tests/api/queues/test_queue/test_reductions.cpp` runs
reductions on a queue.
