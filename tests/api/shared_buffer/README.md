# tests/api/shared_buffer

- `test_region_map.cpp`: random reads, writes and copies over parts of a buffer, by users in several
  lanes and memories, against a list that knows for each byte who wrote it last and who read it
  since; and the cuts, the readers that have ended and an empty buffer, one by one.
- `test_shared_buffer/test_data.cpp`: numbers move between two devices with a memory of their own and the
  host, from one thread and from four, and end as a sequential run leaves them; also the final data
  and an allocation that finds no memory.
- `test_command_accesses.cpp`: which bytes are copied for a command, by which queue and behind what.
- `test_host_access.cpp`: what the host waits for, and which commands wait for the host.
- `test_shared_buffer/test_end.cpp`: when a buffer nobody holds is destroyed.
- `test_mutex_keeper.cpp`, `test_mutex_keepers.cpp`, `test_mutex_use.cpp`: when the mutex of a
  program is locked, who shares its keeper, and that the program gets the data before it is unlocked.
- `test_shared_buffer/test_mutex.cpp`: the program and commands on a device with a memory of its own
  see each other's numbers, and the end of a buffer leaves its mutex free.
- `test_buffer_copies.cpp`: one copy per memory, allocated at its first use.
- `test_access_user.cpp`, `test_earlier_users.cpp`: which user covers which.
- `test_final_data.cpp`: who gets the data.
- `compile_byte_range.cpp`, `compile_memory_id.cpp`, `compile_region_access.cpp`: values.
- `compile_guarded_data.cpp`: an interface.

| Helper | Holds |
| --- | --- |
| `region_history.hpp` | The random steps of the region map and the list they are checked against |
| `number_history.hpp` | Random copies between two halves of a part of a buffer, and uses of the host |
| `separate_device.hpp` | A host device that buffers take for one with a memory of its own |
| `counted_memory.hpp`, `kept_contents.hpp` | The callbacks of a buffer, which count their calls |
| `program_mutex.hpp` | A mutex as a program holds it, with its callbacks |
| `held_buffer.hpp`, `recorded_command.hpp` | A share of a buffer; a command with accesses |

The tests that name calls run over `modules/runtime/recording_backend/`, the ones that compare data
over the host backend.
