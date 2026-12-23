# library_boundary

An internal module: `at_boundary(action, work)`, which keeps exceptions inside the library.

Every exported function of the api tier runs its body through it. A `std::bad_alloc` becomes
`Status::OutOfHostMemory`. Any other exception is logged as one `ERROR` line and becomes
`Status::BackendFailure`. A program may use another C++ runtime than the library, and an exception
that crosses from one to the other ends the process or worse.

The module depends on `logging` and `status`.
