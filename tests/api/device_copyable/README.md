# tests/api/device_copyable

- `compile_is_device_copyable.cpp`: numbers and plain structs reach a device, a `std::string` does
  not. A class a program declares counts, alone, in an array and inside each holder of the standard
  library, and one of the same shape that it does not declare counts nowhere.
