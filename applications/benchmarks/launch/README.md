# applications/benchmarks/launch

Launches one group of an empty kernel in six ways on the default device and prints what a launch
costs in each.

| Line | What launches |
| --- | --- |
| `bare_cuLaunchKernel` | A loop over the driver's function, with a module, a stream and an argument buffer of its own; on a CUDA device only |
| `core_launch` | `SushiSYCL::launch` over an in-order queue of the runtime, with no lock and no event |
| `sycl_parallel_for` | The shortcut of an in-order `sycl::queue` |
| `sycl_nd_launch` | `nd_launch` of the enqueue functions |
| `sycl_submit_pointer` | A command group whose kernel holds a USM pointer |
| `sycl_submit_accessor` | A command group whose kernel holds an accessor |

The first five pass an argument of the same size. The accessor of the last one is larger than a
pointer, so its argument is too.

## What is timed

A sample is a number of launches and the wait behind them. The ways take turns, one sample each, so
a change in the load of the machine reaches all of them. Each way has two lines, both in
microseconds per launch, with the median and the quartiles of its samples:

- `<way>_call`: until the last launch of the sample returned.
- `<way>_finished`: until its last kernel had ended.

A launch the device refuses ends the run with `<way> wrong` and exit code 1.

## Options

| Option | Default | Sets |
| --- | --- | --- |
| `--samples N` | 100 | The timed samples of each way |
| `--warm-ups N` | 10 | The untimed samples before them |
| `--launches N` | 200 | The launches of one sample |
| `--group-size N` | 64 | The work-items of the one group |

## Files

- `main.cpp`: opens the queue and the ways, and prints the device and the build type.
- `launch_path.hpp`: the interface of a way to launch.
- `bare_cuda_path.hpp`: the loop over the driver, which finds the device by its UUID.
- `core_queue.hpp`: a queue of the runtime as the direct functions take it. It launches a kernel
  whose code a SYCL queue has found before.
- `kernel_paths.hpp`: the empty kernels, and the five ways that launch them. It is the one source
  compiled by `sushisycl++`, in C++26.
- `launch_timing.hpp`, `run_options.hpp`: the samples with their quartiles, and the command line.
