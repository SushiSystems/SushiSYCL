# package_resolver.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares the port through which the project service obtains the Sushi libraries to link.

``package_resolver_system.py`` answers it from the machine, ``package_resolver_memory.py`` for tests.
"""

from __future__ import annotations

from collections.abc import Callable
from pathlib import Path
from typing import Protocol

from sushicore.provision.sushi_packages import PackageSet


class PackageResolver(Protocol):
    """Chooses, and builds when missing, a package of every library the project links."""

    def resolve(self, root: Path, build_type: str, compiler: str, report: Callable[[str], None],
                warn: Callable[[str], None]) -> PackageSet:
        """Returns the packages of *build_type* built with *compiler* for the checkout *root*.

        Args:
            report: Receives one ``reused`` or ``built`` line per library.
            warn: Receives the warnings of the search.

        Raises:
            sushicore.provision.sushi_packages.PackageError: A package cannot be chosen or built.
        """
        ...
