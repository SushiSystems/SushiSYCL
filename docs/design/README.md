# Design map

One document per topic. Look the topic up here before writing; extend the document that exists.

A topic's `**Modules:**` line names modules that exist. The modules a topic plans are in the table of
its Design section, and each joins the `**Modules:**` line in the commit that creates it.

## Topics

<!-- topics:begin -->
| Topic | State | About |
| --- | --- | --- |
| [API](API/README.md) | Open | The public interfaces: the SYCL 2020 surface consumers include and the direct interface it is built on, their headers, names, errors, ABI namespace and C++26 |
| [BACKENDS](BACKENDS/README.md) | Open | The plugins that execute work: cuda over the CUDA Driver API and host over a worker pool with fibers for work-group barriers |
| [COMPILATION](COMPILATION/README.md) | Open | How a SYCL source becomes a host object with embedded device images: the sushisycl++ driver, the clang front-end hooks, device code per target and the consumer's CMake package |
| [DEVICE_LIBRARY](DEVICE_LIBRARY/README.md) | Open | The code a kernel runs: work-item queries, barriers, sub-groups, atomics, math, half and matrix fragments, written once per device target |
| [EXTENSIONS](EXTENSIONS/README.md) | Open | The oneAPI extensions the consumers use besides graphs, each a module behind a runtime capability |
| [FIRST_RELEASE](FIRST_RELEASE/README.md) | Open | What v0.1.0 contains and how it is accepted: every SYCL repository of the stack builds, passes its tests and keeps its speed on SushiSYCL |
| [GRAPH](GRAPH/README.md) | Open | sycl_ext_oneapi_graph: recording and building command graphs and executing them as native backend graphs |
| [RUNTIME](RUNTIME/README.md) | Open | The backend-neutral runtime: plugin interfaces, kernel registry, the in-order queue and its marks, USM, device selection and failure tracking |
<!-- topics:end -->
