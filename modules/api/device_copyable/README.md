# device_copyable

`sycl::is_device_copyable`, the trait of the types whose objects reach a device as a copy of their
bytes.

- `SushiSYCL/device_copyable/is_device_copyable.hpp`: the trait and `sycl::is_device_copyable_v`.

A type counts when its copy constructor and its destructor do nothing of their own; how it is
assigned does not matter, since nothing is assigned. An array, `std::array`, `std::optional`,
`std::pair`, `std::tuple` and `std::variant` count when what they hold does. A program may
specialise the trait for a class of its own.

A `sycl::buffer` and a reduction ask the trait about their element type. A kernel object cannot be
asked, because C++ gives no list of what a lambda holds: a launch refuses one whose destructor does
something, which a `std::string` or a `std::vector` among its captures brings about
(`modules/direct/commands/`). `SYCL_DEVICE_COPYABLE`, the macro of a compiler that looks into a
kernel object, is not defined.

The module depends on the standard library alone. The tests are in `tests/api/device_copyable/`.
