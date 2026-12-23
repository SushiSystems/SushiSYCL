# reduction

`sycl::reduction` and `sycl::reducer`: kernels that combine a value of every item into a variable.

| Header | Holds |
| --- | --- |
| `reduction.hpp` | `sycl::reduction()`, over a USM pointer, with or without an identity |
| `buffer_reduction.hpp` | `sycl::reduction()`, over a buffer of one element |
| `reduction_properties.hpp` | `property::reduction::initialize_to_identity` |
| `reducer.hpp` | `sycl::reducer`, with `combine()`, `identity()` and the operators |
| `identity_source.hpp` | `KnownIdentity`, `GivenIdentity` and `NoIdentity` |
| `partial_value.hpp` | `SeededPartial` and `OptionalPartial`, what some work-items have combined so far |
| `reduction_term.hpp` | `ReductionTerm`, one reduction; the object `sycl::reduction` returns |
| `term_pack.hpp` | `TermPack`, the reductions of one kernel, treated as one |
| `reduction_arguments.hpp` | What tells the reductions of a `parallel_for` from its kernel |
| `range_slice.hpp` | `RangeSlice`, the places of a range one work-item visits |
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

Each work-item combines into partial values of its own. The work-items of a group combine theirs with
the group's reduction, and the groups meet in the tree of `modules/direct/combining_tree/`, in memory
the queue lends (`KernelScratch`). The last group writes the variables. No other work-item touches
them, so a variable may be in host, device or shared memory.

The values are combined in the order of the groups. On one device, a reduction over the same range
gives the same bits in every run.

## Identities

Without an identity a partial value says whether it holds anything, so any associative operator works.
`initialize_to_identity` then throws `errc::invalid`. An empty range runs no kernel of the program and
still finishes the reductions: a variable that starts from its identity gets it.

## Buffers

A reduction over a buffer takes its element as an accessor would and goes on with its address. It
needs the old value unless it starts from its identity. A buffer of another size throws
`errc::invalid`.

Reductions over a `sycl::span` are not declared, as that type is not yet.

The module depends on `buffers`, `combining_tree`, `commands`, `current_target`, `device_copyable`,
`exceptions`, `group_algorithms`, `index_space`, `item_shapes`, `launch_options`, `launch_shapes`,
`properties`, `target_contract` and `work_groups`.

The tests are in `tests/api/reduction/`; `tests/api/queues/test_queue/test_reductions.cpp` runs
reductions on a queue.
