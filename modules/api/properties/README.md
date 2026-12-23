# properties

`sycl::property_list`, the list a SYCL object is made with, and the traits that say what a property
is.

A property is a type for which `sycl::is_property<T>` is true. The module that owns the property
declares that, and `sycl::is_property_of<T, Object>` for each class that takes it:
`modules/api/queues/` does so for `property::queue::in_order`. This module knows no property.

`has_property<T>()` and `get_property<T>()` look a property up by its type. `sycl::property_list`
throws nothing itself: a class asks `has_property` first and throws its own exception.

The module depends on no other one.
