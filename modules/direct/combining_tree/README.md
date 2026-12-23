# combining_tree

How the work-groups of one kernel combine a value each, in kernel code.

| Header | Holds |
| --- | --- |
| `combine_groups.hpp` | `combine_groups()`, which one work-item of every group calls, and `combining_scratch<Value>(groups)`, the memory it needs |

The groups are the leaves of a tree in which up to 32 values meet at a node. A group writes its value
and counts itself at its node. The group that finds it is the last one combines the values of the node
and goes on to the node above; the others return. The last group of all gets the total. Three
properties follow:

- No group waits for another, so the groups may run in any order and any number at a time.
- The values are combined in the order of the groups, so a sum of floating-point numbers is the same
  in every run that has the same groups.
- The last group at a node sets its counter back to 0, so the next kernel finds the memory as this one
  did.

A `Value` is any type whose bytes can be copied, and the only atomic operations are those on the
counters. The memory is a `ScratchMemory` of `modules/direct/commands/`.

The module depends on `commands`, `current_target` and `target_contract`. The tests are in
`tests/direct/combining_tree/`.
