# package_check.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Installs a tree and builds and runs its consumer against the install."""

from __future__ import annotations

from pathlib import Path

from .installed_consumer import InstalledConsumer, build_against_install
from .workspace import Workspace

K_PACKAGE = InstalledConsumer("Package consumer", Path("tests", "package"), "package")


def check_package(space: Workspace, tree: Path, env: dict[str, str], config: str) -> int:
    """Installs *tree*, then builds and runs the consumer of tests/package/ against the install."""
    rc = build_against_install(space, tree, env, config, K_PACKAGE)
    if rc != 0:
        return rc
    return space.driver.ctest_run(space.config, tree / K_PACKAGE.folder, env, config=config)
