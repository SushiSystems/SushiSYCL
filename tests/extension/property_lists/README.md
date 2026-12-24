# tests/extension/property_lists

- `compile_properties.cpp`: a list holds what it was given, finds a property by its key, and is one
  type in every order.
- `compile_property_value.cpp`: a value knows its key and its parameter and compares by its type.
- `compile_property_order.cpp`: the number of a name is its FNV-1a hash, checked against the values
  of the hash's reference code.
- `compile_sorted_values.cpp`: values come out sorted by the numbers of their keys.

`listed_properties.hpp` declares the properties the checks put into lists.
