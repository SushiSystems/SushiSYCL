# Glossary

The words this repository's documents use. No word names code yet; each gives the meaning the
design intends, and the design topic that defines it.

| Word | Meaning |
| --- | --- |
| Front end | The clang that parses a SYCL source in each pass; v0.1.0 uses intel/llvm's (COMPILATION) |
| Pass | One run of the front end over a source: the host pass, or a device pass for one target (COMPILATION) |
| Target | What a pass compiles for: `nvidia_gpu_sm_<NN>` or `host` (COMPILATION) |
| Device image | The device code one source carries for its targets, embedded in its object; owned by `foundation/device_image` (COMPILATION) |
| Integration header | The header the driver writes per source, holding the image and its registration (COMPILATION) |
| Binary anchor | A hidden variable, one per binary, whose address tells the runtime which binary registered an image (COMPILATION) |
| Kernel slot | A per-kernel, per-binary variable that keeps the backend's handle after the first launch (COMPILATION) |
| Host invoker | The template instantiated in the host pass that runs a kernel on the host device (COMPILATION) |
| Target contract | The primitives every target supplies, checked by one concept (DEVICE_LIBRARY) |
| Fiber | A user-mode execution context; the host target runs one per work-item of a work-group (DEVICE_LIBRARY) |
| Backend | A device interface the runtime drives through a plugin: `cuda` or `host` (BACKENDS) |
| Plugin | A shared library that implements a backend for the runtime (RUNTIME) |
| Capability | An interface a backend implements only when it supports the feature, such as graphs (RUNTIME) |
| Stream | One in-order lane of a backend's work; a CUDA stream on `cuda` (RUNTIME) |
| Marker | A point in a stream the runtime waits on or times; a CUDA event on `cuda` (RUNTIME) |
| Lazy marker | A marker recorded the first time its SYCL event is used rather than at submission (API) |
| Mark | A point in a queue's order, recorded when the program asks, that another queue or the host waits for (RUNTIME) |
| Direct interface | SushiSYCL's own interface, in the house style, on which the SYCL surface is built (API) |
| Runtime root | The one runtime object of a process, built on first use (RUNTIME) |
| USM | Unified shared memory: device, shared and host allocations addressed by pointer (API) |
| Command graph | Commands and their dependencies recorded once and launched many times (GRAPH) |
| Extension | An interface beyond SYCL 2020, defined by its vendor's specification, with a feature-test macro (EXTENSIONS) |
| First release | v0.1.0: the release at which every SYCL repository of the stack builds, passes and keeps its speed on SushiSYCL (FIRST_RELEASE) |
