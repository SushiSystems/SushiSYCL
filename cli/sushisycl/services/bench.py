# bench.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Runs the benchmark programs of a tree, or one scenario."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path

from ..config import PROFILE
from .build_trees import build_dir
from .build_type import K_BENCHMARK_TYPE, K_CMAKE_BUILD_TYPE, BuildType, resolve_build_type
from .workspace import Workspace, current_workspace

K_BENCHMARK_FOLDER = "benchmarks"
K_BENCHMARK_PREFIX = "sy_bench_"


def benchmark_programs(folder: Path) -> list[Path]:
    """Returns the benchmark programs in *folder*, sorted by name."""
    if not folder.is_dir():
        return []
    return sorted(path for path in folder.iterdir()
                  if path.is_file() and path.name.startswith(K_BENCHMARK_PREFIX)
                  and path.suffix in ("", ".exe"))


def bench(build_type: BuildType | None = None, scenario: str | None = None,
          options: Sequence[str] = (), workspace: Workspace | None = None) -> int:
    """Runs every built benchmark of a module in name order, or the one program *scenario* names.

    Args:
        build_type: The build whose programs run; release when None, the type that ships.
        scenario: A folder of applications/benchmarks, whose program gets *options*.
        workspace: The checkout to run in; none uses the one `sy` runs in.

    Returns:
        The first non-zero exit code among the programs, 1 when the tree has none, or 2 for options
        without a scenario to take them.
    """
    space = workspace or current_workspace()
    root = space.root
    build_type = resolve_build_type(build_type, K_BENCHMARK_TYPE)
    tree = build_dir(root, None, build_type)
    config = K_CMAKE_BUILD_TYPE[build_type]
    if options and scenario is None:
        space.console.error(f"only a scenario takes options, as in "
                            f"{PROFILE.program} bench launch -- --samples 50")
        return 2
    folder = tree if scenario else tree / K_BENCHMARK_FOLDER / config
    programs = [program for program in benchmark_programs(folder)
                if scenario is None or program.stem == K_BENCHMARK_PREFIX + scenario]
    if not programs:
        wanted = f"no benchmark {scenario}" if scenario else "no benchmark program"
        space.console.error(f"{wanted} in {folder}; "
                            f"run {PROFILE.program} build --benchmarks --type release first")
        return 1
    env = space.build_env(tree)
    code = 0
    for program in programs:
        space.console.header(program.name)
        code = code or space.runner.run([str(program), *options], root, env)
    return code
