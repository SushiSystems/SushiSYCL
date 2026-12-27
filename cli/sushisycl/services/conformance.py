# conformance.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Builds the categories of SYCL-CTS that SushiSYCL answers to against an install and runs them."""

from __future__ import annotations

from collections.abc import Sequence
from pathlib import Path

from ..config import PROFILE
from .build_trees import build_dir
from .build_type import K_CMAKE_BUILD_TYPE, BuildType, resolve_build_type
from .conformance_report import read_results
from .installed_consumer import InstalledConsumer, build_against_install
from .workspace import Workspace, current_workspace

K_CONFORMANCE = InstalledConsumer("SYCL-CTS", Path("tests", "package", "conformance"), "conformance")
K_CONFORMANCE_TYPE = BuildType.RELEASE
#: Where CTest keeps its files, and where the suite's programs write the device they ran on.
K_TESTING_FOLDER = "Testing"


def conformance(build_type: BuildType | None = None, defines: Sequence[str] = (),
                workspace: Workspace | None = None) -> int:
    """Installs a built tree, builds tests/package/conformance/ against it and prints each result.

    Args:
        build_type: Whose tree to install; release when None. The tree is not built here.
        defines: `VAR=VALUE` cache variables of the project, such as SY_GPU_TARGETS.
        workspace: The checkout to test; none tests the one `sy` runs in.

    Returns:
        The exit code of the first step that failed, or 1 when there is no tree, or when a program
        did not name its device or did not reach its summary.
    """
    space = workspace or current_workspace()
    build_type = resolve_build_type(build_type, K_CONFORMANCE_TYPE)
    tree = build_dir(space.root, None, build_type)
    if not (tree / "CMakeCache.txt").is_file():
        space.console.error(f"{tree} holds no build. Run `{PROFILE.program} build --type "
                            f"{build_type.value}` first.")
        return 1
    config, env = K_CMAKE_BUILD_TYPE[build_type], space.build_env(tree)
    rc = build_against_install(space, tree, env, config, K_CONFORMANCE, defines)
    if rc != 0:
        return rc

    suite = tree / K_CONFORMANCE.folder
    junit = suite / K_TESTING_FOLDER / "conformance.xml"
    # A result of an earlier run must not stand in for a program that does not start.
    for old in (junit, *(suite / K_TESTING_FOLDER).glob("*.info")):
        old.unlink(missing_ok=True)
    rc = space.driver.ctest_run(space.config, suite, env, config=config, output_junit=junit)
    results = read_results(junit, suite / K_TESTING_FOLDER)
    for result in results:
        (space.console.info if result.is_complete else space.console.error)(result.line())
    if rc == 0 and not (results and all(result.is_complete for result in results)):
        space.console.error("SYCL-CTS left no complete result.")
        return 1
    return rc
