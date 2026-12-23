# fiber

An internal module: `FiberSet` of `SushiSYCL/fiber/fiber_set.hpp`, stacks one thread switches
between. The host backend runs the work-items of a group on them.

- `add()` gives a fiber a stack and returns its place. The fiber starts at the set's body when it is
  first switched to, and the body never returns.
- `switch_to()` suspends the running place and goes on with another. Place 0, `K_THREAD`, is the
  thread itself.
- `enter()` lets the calling thread switch to the fibers. It is called once, and no other thread
  switches the set.
- The destructor ends the suspended fibers, also after their thread has ended. No destructor of an
  object on their stacks runs.

A set has no lock. Fibers a set holds are never given back before the set ends.

## Platforms

| System | Fiber | Stack |
| --- | --- | --- |
| Windows | `CreateFiberEx` and `SwitchToFiber`, which keep the floating-point modes | Reserved by the system, 8 KiB committed at once. A thread that calls `enter()` becomes a fiber and is turned back when it ends |
| Linux | A register switch in assembly for x86-64 and AArch64, `stack_switch_linux.cpp` | 256 stacks per `mmap`; the first 64 of a set end at a page nobody may touch, so an overflow there faults |

One mapping per 256 stacks keeps a set with a thousand fibers far below the number of mappings Linux
gives a process (65,530 by default). A guard page costs two mappings, and that is why only the first
64 stacks have one.

Under AddressSanitizer and ThreadSanitizer the Linux adapter announces every switch
(`sanitizer_switch.hpp`). AddressSanitizer keeps the shadow frames of a fiber that ends while it is
suspended until the process ends.

The module depends on the standard library and the system alone.

The tests are in `tests/foundation/fiber/`.
