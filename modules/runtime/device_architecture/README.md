# device_architecture

The question a backend answers about the architecture of its device. The module depends on
`device_info`.

`architecture_query.hpp` declares `K_DEVICE_ARCHITECTURE`. The answer is the number
`architecture_number` of `target_contract` gives the architecture: an NVIDIA GPU's compute
capability, an AMD GPU's `gfx` version, an Intel GPU's graphics version or the instruction set of
the host. A target's `K_ARCHITECTURE` is a number of the same kind, so a kernel and its device
compare equal. A backend that cannot name the architecture answers 0.

The tests are in `tests/runtime/device_architecture/`.
