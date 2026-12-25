# workspace.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds the checkout a service acts on and what it reaches the outside through."""

from __future__ import annotations

from collections.abc import Callable, Mapping, Sequence
from dataclasses import dataclass
from functools import cached_property
from pathlib import Path

from sushicore.build_tree import package_build_type
from sushicore.cmake_driver import CMakeDriver
from sushicore.proc import CommandRunner, Runner
from sushicore.provision.sushi_packages import PackageSet, RunDirs

from .. import console
from ..config import PROFILE, Config, find_project_root, load_config
from ..env import load_build_env
from ..package_resolver import PackageResolver
from ..package_resolver_system import StorePackages
from .build_type import BuildType
from .checkers import package_checkers, rules_of
from .sanitizer import Sanitizer
from .service_console import ServiceConsole

#: The folders of the shared libraries a tree linked, kept in the tree for the commands that run it.
K_RUN_DIRS = RunDirs.for_module("sushisycl")


@dataclass(frozen=True)
class Workspace:
    """Holds what a service acts on and acts through.

    Attributes:
        root: The checkout's root folder.
        config: The resolved configuration.
        console: Where the service prints.
        runner: What starts cmake, ctest, the checkers and the programs.
        environment: The environment the started commands run under; ``None`` assembles it per
            tree through ``sushisycl.env.load_build_env``.
        checkers: Returns the modules of the shared checkers `sy check --report` and `--rule` run
            one by one; none reads the list ``sushicore.tools.check_all`` runs.
        list_rules: Returns the rules a checker module lists; none starts it with --list-rules.
        packages: What chooses the Sushi libraries to link; none asks the store of this machine.
    """

    root: Path
    config: Config
    console: ServiceConsole
    runner: CommandRunner
    environment: Mapping[str, str] | None = None
    checkers: Callable[[], Sequence[str]] | None = None
    list_rules: Callable[[str], frozenset[str]] | None = None
    packages: PackageResolver | None = None

    @cached_property
    def driver(self) -> CMakeDriver:
        """Returns the cmake and ctest driver over this workspace's console and runner."""
        return CMakeDriver(self.console, self.runner)

    def shared_checkers(self) -> Sequence[str]:
        """Returns the module of each shared checker, in the order SushiCore's check runs them."""
        return (self.checkers or package_checkers)()

    def rules_of(self, module: str) -> frozenset[str]:
        """Returns the rule names the checker *module* lists."""
        return (self.list_rules or rules_of)(module)

    def build_env(self, tree: Path) -> dict[str, str]:
        """Returns the environment cmake, ctest and the programs run under for *tree*.

        The folders of the shared libraries the tree linked come first on the search path.
        """
        env = (load_build_env(self.config, tree) if self.environment is None
               else dict(self.environment))
        K_RUN_DIRS.prepend(env, K_RUN_DIRS.read(tree), self.config.is_windows)
        return env

    def resolve_packages(self, build_type: BuildType,
                         sanitizer: Sanitizer | None = None) -> PackageSet:
        """Returns a built package of every Sushi library a tree of *build_type* links.

        A Debug tree and a sanitizer's tree link Release packages.

        Raises:
            sushicore.provision.sushi_packages.PackageError: A package cannot be chosen or built.
        """
        resolver = self.packages or StorePackages(self.config)
        return resolver.resolve(self.root,
                                package_build_type(build_type.value, sanitizer is not None),
                                self.config.resolved_compiler(), self.console.info,
                                self.console.warn)


def current_workspace() -> Workspace:
    """Returns the workspace of the checkout `sy` runs in, with the real console and runner."""
    return Workspace(find_project_root(), load_config(), console,
                     Runner(console, PROFILE.program))
