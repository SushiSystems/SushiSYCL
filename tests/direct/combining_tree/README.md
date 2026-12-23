# tests/direct/combining_tree

- `test_combine_groups.cpp`: 1 to 40,000 groups arrive in a shuffled order and meet once, in the order
  of their numbers, and leave every counter at 0; three threads bring 1,500 groups 50 times through
  the same memory.

The value of a group is the run of group numbers it stands for. Two runs join only when the second
begins where the first ends, so a group that is lost, comes twice or comes late shows in the total.
