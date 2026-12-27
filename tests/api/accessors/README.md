# tests/api/accessors

- `test_accessor.cpp`: the types deduced from each constructor, the conversions, placeholders, the
  properties, and the address an accessor has inside a command group.
- `test_host_accessor.cpp`: blocks, single elements, properties, copies and an accessor without
  elements on the host.
- `test_accessed_elements.cpp`, `test_element_iterator.cpp`: indices and walks over a block of 2 x 2
  x 3 inside one of 3 x 4 x 5.
- `test_accessor_arguments.cpp`: the elements a constructor refuses, and when the old data counts.
- `test_accessor_parts.cpp`: what a command reads from an accessor, before and after `require`.
- `test_accessor_properties.cpp`: the property an accessor remembers, and the others.

Kernels with accessors are in `tests/api/queues/`.
