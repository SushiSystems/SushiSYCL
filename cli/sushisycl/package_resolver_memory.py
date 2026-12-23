# package_resolver_memory.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Answers the package port from memory, for tests."""

from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path
from typing import final

from sushicore.provision.sushi_packages import PackageError


@final
@dataclass
class MemoryPackages:
    """Answers with itself as the set of packages and records what it was asked.

    Attributes:
        config_dir: The folder of SushiLog's package files.
        run_dir: The folder of its shared library.
        problem: Makes every request fail with this text when it is not empty.
        asked: The build type and the compiler of every request, in order.
    """

    config_dir: str = "/store/sushilog/lib/cmake/SushiLog"
    run_dir: str = "/store/sushilog/lib"
    problem: str = ""
    asked: list[tuple[str, str]] = field(default_factory=list)

    def resolve(self, root: Path, build_type: str, compiler: str, report: Callable[[str], None],
                warn: Callable[[str], None]) -> MemoryPackages:
        """Records the request and returns this object, or raises when ``problem`` is set."""
        self.asked.append((build_type, compiler))
        if self.problem:
            raise PackageError(self.problem)
        return self

    def definitions(self) -> list[str]:
        """Returns the argument that names SushiLog's package files."""
        return [f"-DSushiLog_DIR={self.config_dir}"]

    def run_dirs(self, platform: str) -> list[str]:
        """Returns the folder of SushiLog's shared library."""
        return [self.run_dir]
