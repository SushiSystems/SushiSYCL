# span

`sycl::span`, a view of elements that lie side by side. SYCL 2020 takes `std::span` of C++20 into
its own namespace.

| Header | Holds |
| --- | --- |
| `span.hpp` | `sycl::span`, with its deduction guides |
| `span_size.hpp` | `sycl::dynamic_extent`, and `SpanSize`, which keeps a number of elements the type does not say |
| `span_sources.hpp` | Which arrays, ranges and other spans a span may show |

`sycl::span` is one class in every mode of the language and never another name of `std::span`. A
function that takes a `sycl::span` therefore has the same name in a C++17 source and in a C++26
source, and the two link. Each may be made from a variable of the other,
as from any range of elements that lie side by side.

It has the members `std::span` has in C++20. An iterator is a pointer. `std::as_bytes` and
`std::as_writable_bytes` have no counterpart here, as SYCL 2020 names neither. A span of a fixed
extent is as large as a pointer.

A span is device copyable: a kernel gets the pointer and the size, and the elements have to be in
memory the device reads.

The module depends on the standard library alone. The tests are in `tests/api/span/`;
`modules/api/reduction/` reduces over a span.
