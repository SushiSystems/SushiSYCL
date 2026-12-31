# shuffle_groups

The group algorithms of every target whose sub-groups pass 32-bit words between their lanes: NVIDIA,
AMD and Intel GPUs. Its header compiles from C++17 on.

`SushiSYCL/shuffle_groups/shuffle_groups.hpp` declares `ShuffleGroups<Target>`. A target derives from
it and gets `select`, `reduce`, `any`, `inclusive_scan` and `exclusive_scan` over a `GroupScope`. It
gives:

- `shuffle(word, lane)`, the word that lane of the sub-group passes.
- `any_lane(value)`, whether the value is true for a lane of the sub-group, which a GPU answers with
  one instruction.
- `local_linear_id()`, `sub_group_id()`, `sub_group_count()`, `sub_group_local_id()` and
  `sub_group_size()`.
- `barrier(scope, visibility)` and `static_local<Size, Alignment>()`.
- `K_MAX_SUB_GROUPS`, the sub-groups of the largest work-group.

In a sub-group the distance between two lanes doubles with each step, so 32 lanes take five steps and
combine in the order of their numbers. In a work-group one lane of each sub-group writes its part to
local memory, and the first lane of the sub-group that reads combines the parts in order. A
work-group of one sub-group uses neither local memory nor a barrier. A target that can answer `any`
over a work-group with one instruction has an `any` of its own, which replaces the one here. NVIDIA's
target has.

A value moves as 32-bit words and is written as bytes, so its type needs no assignment.

Every function is inlined into the kernel: the front end finds a kernel's static local memory there.

The module depends on `target_contract`.

The tests are in `tests/device/shuffle_groups/`. They run the algorithms on the host's sub-groups.
