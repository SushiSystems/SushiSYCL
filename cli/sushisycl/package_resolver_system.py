# package_resolver_system.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Obtains the Sushi libraries from the package store of the machine."""

from __future__ import annotations

from collections.abc import Callable
from pathlib import Path
from typing import final

from sushicore.provision.sushi_packages import PackageSet

from .config import Config


@final
class StorePackages:
    """Answers the ``PackageResolver`` port through the store sushicore keeps on this machine.

    A package the store lacks is built through the library's own CLI.

    Args:
        config: The resolved configuration, which names the store and the tools of the build.
    """

    def __init__(self, config: Config) -> None:
        """Keeps the configuration."""
        self._config = config

    def resolve(self, root: Path, build_type: str, compiler: str, report: Callable[[str], None],
                warn: Callable[[str], None]) -> PackageSet:
        """Returns the packages ``cli/sushistack.deps.toml`` pins, at the commits it pins."""
        return self._config.sushi_packages(root, build_type, report=report, warn=warn,
                                           compiler=compiler)
