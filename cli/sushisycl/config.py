# config.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Loads the layered configuration of `sy` and finds the compiler and generator it builds with.

The layers and the compiler search order are in cli/README.md, "config.py".
"""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

from sushicore.module_config import ModuleConfig
from sushicore.profile import ModuleProfile
from sushicore.stack_config import StackConfig

from .host import Host
from .host_system import SystemHost

PROFILE = ModuleProfile(
    name="SushiSYCL",
    program="sy",
    env_prefix="SY",
    root_marker="CMakeLists.txt",
    env_fields=("cxx", "generator", "cmake_exe", "ctest_exe", "ninja_exe", "vs_vcvars",
                "vcpkg_root", "vcpkg_triplet"),
)

#: The compiler a consumer's package build hands the CLI; it outranks the configured one.
K_STACK_CXX_ENV = "SUSHISTACK_CXX"

_MODULE = ModuleConfig(PROFILE, use_workspace_config=True)

find_project_root = _MODULE.find_project_root
config_dir = _MODULE.config_dir


@dataclass
class Config(StackConfig):
    """Holds the resolved tool configuration of the SushiSYCL build for this platform.

    The toolchain and the vcpkg tree of the shared dependency root come from ``StackConfig``.
    """

    # Empty, so CMake picks the platform default when no compiler is found.
    generator: str = ""

    # The compiler SUSHISTACK_CXX names; empty outside a package build. It outranks `cxx`.
    stack_cxx: str = ""

    def _toolchain_clang(self, host: Host) -> str:
        """Returns the clang++ of the toolchain ``llvm_root`` names, or '' when it has none."""
        if not self.llvm_root:
            return ""
        name = "clang++.exe" if self.is_windows else "clang++"
        return host.which(str(Path(self.expand(self.llvm_root)) / "bin" / name)) or ""

    def resolved_compiler(self, root: Path | None = None, host: Host | None = None) -> str:
        """Returns the C++ compiler, or '' to leave the choice to CMake.

        SUSHISTACK_CXX comes first, then the pinned one, the provisioned toolchain's and the
        clang++ on the path of *host*.

        Args:
            root: Not read; ``StackConfig`` passes the checkout.
        """
        host = host or SystemHost()
        if self.stack_cxx:
            return self.expand(self.stack_cxx)
        if self.cxx:
            return self.expand(self.cxx)
        return self._toolchain_clang(host) or host.which("clang++") or ""

    def resolved_ninja(self, host: Host | None = None) -> str:
        """Returns the ninja to hand CMake, or '' when none is pinned and none is on *host*."""
        if self.ninja_exe:
            return self.expand(self.ninja_exe)
        return (host or SystemHost()).which("ninja") or ""

    def resolved_generator(self, host: Host | None = None) -> str:
        """Returns the pinned generator, else Ninja with a compiler and ninja found, else ''."""
        if self.generator:
            return self.generator
        if self.resolved_compiler(host=host) and self.resolved_ninja(host):
            return "Ninja"
        return ""

    def is_multi_config(self, host: Host | None = None) -> bool:
        """Returns whether the generator picks the build type at build time (Visual Studio)."""
        generator = self.resolved_generator(host)
        if generator == "":
            return self.is_windows
        return generator.startswith(("Visual Studio", "Xcode"))


def load_config(host: Host | None = None) -> Config:
    """Returns the layered configuration, with SUSHISTACK_CXX read from *host*."""
    cfg = _MODULE.load(Config)
    cfg.stack_cxx = (host or SystemHost()).variable(K_STACK_CXX_ENV)
    return cfg
