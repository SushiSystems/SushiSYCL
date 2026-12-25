# tests/runtime/backend_interface

- `test_device.cpp`: `ask()` returns the answer, or says whether the device lacks it or gave the
  wrong type.
- `test_device_flag.cpp`: the kind of a device and its graphs are answered without the backend, and
  every other question is the backend's.
- `test_backend_object.cpp`, `test_class_key.cpp`: an object is returned as its own class and refused
  as any other, by a key that belongs to one class.
- `compile_own_object.cpp`: a class that does not say whose it is stays abstract.
- `test_context.cpp`: `capability()` returns a feature the context has and null for another.
- `test_module_cache.cpp`: which image a loader of device images takes, and when it stops.
- `compile_group_limits.cpp`: which group sizes fit a range and a device.
- The other `compile_*.cpp`: each interface is abstract and can be deleted through its base, a
  launch and a copy start with their defaults, and the entry point has the name plugins spell.
