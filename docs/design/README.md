# Design map

One document per topic. Look the topic up here before writing; extend the document that exists.

A topic's `**Modules:**` line names modules that exist. The modules a topic plans are in the table of
its Design section, and each joins the `**Modules:**` line in the commit that creates it.

The tier order in `cmake/SushiSYCLTiers.cmake` and the module tables of the topics were accepted on
2026-12-19 under the owner's delegation. Each module joins its tier's list, with the same-tier
edges it needs, in the commit that creates it; a module that no table names needs the owner.

## Topics

<!-- topics:begin -->
| Topic | State | About |
| --- | --- | --- |
| [API](API/README.md) | Open | The public interface: the SYCL 2020 surface consumers include and the direct tier it launches through, its headers, names, errors, ABI namespace and language modes from C++17 to C++26 |
| [BACKENDS](BACKENDS/README.md) | Open | The plugins that execute work: cuda over the CUDA Driver API, hip over HIP for AMD GPUs, level_zero over Level Zero for Intel GPUs, and host over a worker pool with fibers for work-group barriers |
| [COMPILATION](COMPILATION/README.md) | Open | How a SYCL source becomes a host object with embedded device images: the sushisycl++ driver, the clang front-end hooks, device code per target and the consumer's CMake package |
| [DEVICE_LIBRARY](DEVICE_LIBRARY/README.md) | Open | The code a kernel runs: work-item queries, barriers, sub-groups, atomics, math, half and matrix fragments, written once per device target |
| [EXTENSIONS](EXTENSIONS/README.md) | Open | The oneAPI extensions the consumers use besides graphs, memory and semaphores shared with Vulkan among them, each a module behind a runtime capability |
| [FIRST_RELEASE](FIRST_RELEASE/README.md) | Open | What v0.1.0 contains and how it is accepted: sushiruntime, sushiblas and sushiai build, pass their tests and keep their speed on SushiSYCL, and sushiengine follows |
| [GRAPH](GRAPH/README.md) | Open | sycl_ext_oneapi_graph: recording and building command graphs and executing them as native backend graphs |
| [RUNTIME](RUNTIME/README.md) | Shipped | The backend-neutral runtime: plugin interfaces, kernel registry, the in-order queue and its marks, USM, device selection and failure tracking |
<!-- topics:end -->
