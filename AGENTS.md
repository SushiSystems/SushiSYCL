# Agent instructions

Standard: sushiskills
Company layer: sushisystems
Packs: cpp-code-style, python-code-style, gpu-development

SushiSYCL is the SYCL 2020 implementation of the Sushi libraries, in C++26. What it is meant to be is in its design topics; [`docs/CONTRIBUTING.md`](docs/CONTRIBUTING.md) holds the rules of a change here.

<!-- agent-block:begin -->
## Commands

| To | Run |
| --- | --- |
| Build and test, never through CMake, Ninja or CTest | `sy build`, `sy test` |
| Check, before reporting work as finished | `python -m sushicore.tools check .` |
| See what is open, on a path or next | `sy backlog here <path>`, `sy backlog next` |
| See what a module is meant to be | `sy design owner <path>` |
| Install the hook, once per clone | `python -m sushicore.tools install-hooks .` |

## Work

1. Load `sushiskills` and `sushisystems-specific` first, and the skill of each step when you come to it. The owner's task comes first; with none, take `sy backlog next`.
2. Before changing a module, read its design and its open entries. State is read with the commands above, never from a file or the git log.
3. Finish what the change opens in its own code. The rest gets `sy backlog add`: `P0` or `P1` with `--because`, `P2` or `P3` after the owner's yes with `--approved "<their words>"`.
4. When finished, run `sy backlog close <ID>` and write the changelog line it prints. A commit needs no entry.
5. Where this file and the code disagree on a path, a command or a behaviour, the code is right: follow it and report the line.
<!-- agent-block:end -->
