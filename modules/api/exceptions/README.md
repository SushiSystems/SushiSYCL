# exceptions

The errors of SYCL, and the one place where a status of the library becomes an exception.

| Header | Holds |
| --- | --- |
| `errc.hpp` | `sycl::errc`, `sycl_category()` and `make_error_code` |
| `exception.hpp` | `sycl::exception`, with its code, its text and the context it names |
| `exception_list.hpp` | `sycl::exception_list` and `sycl::async_handler` |
| `failure.hpp` | `require(status, action)`, which throws when a call of the library failed, and `errc_of` |

Exported functions return a `Status` and throw nothing. The inline headers of the SYCL surface call
`require` on it, so an exception is made and caught inside the program's own code, also when the
program uses another C++ runtime than the library.

`exception` keeps its context behind a shared pointer to a type it only declares, so this module does
not depend on `modules/api/devices/`, which defines `sycl::context` and the constructors that take
one.

The category object lives in the library (`shared_error_category.cpp`): error codes are compared by
the address of their category, and every binary of a program has to see the same one.

The module depends on `status` and `version`.
