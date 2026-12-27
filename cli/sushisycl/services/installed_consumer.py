# installed_consumer.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Installs a tree and builds a project of tests/ against the install."""

from __future__ import annotations

from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

from .cmake_steps import compile_tree, compiler_arguments, configure_tree
from .workspace import Workspace

K_PREFIX_FOLDER = "package-prefix"


@dataclass(frozen=True)
class InstalledConsumer:
    """Names a CMake project that finds SushiSYCL as an installed package.

    Attributes:
        title: The header printed before it is built.
        source: Its folder below the checkout.
        folder: The name of its build tree, which lies inside the tree that is installed.
    """

    title: str
    source: Path
    folder: str


def build_against_install(space: Workspace, tree: Path, env: dict[str, str], config: str,
                          consumer: InstalledConsumer, defines: Sequence[str] = ()) -> int:
    """Installs *tree*, then configures and compiles *consumer* against the install.

    Args:
        config: The CMake build type of *tree*, which the consumer takes too.
        defines: `VAR=VALUE` cache variables of the consumer.
    """
    root, cfg, driver = space.root, space.config, space.driver
    prefix = tree / K_PREFIX_FOLDER
    consumer_tree = tree / consumer.folder
    space.console.header(consumer.title)
    rc = space.runner.run([driver.cmake(cfg), "--install", str(tree), "--config", config,
                           "--prefix", str(prefix)], root, env)
    if rc != 0:
        return rc
    command = [driver.cmake(cfg), "-S", str(root / consumer.source), "-B", str(consumer_tree),
               f"-DCMAKE_BUILD_TYPE={config}", f"-DCMAKE_PREFIX_PATH={prefix}",
               *compiler_arguments(cfg), *(f"-D{define}" for define in defines)]
    rc = configure_tree(space, consumer_tree, config, command, defines, env,
                        source=root / consumer.source)
    if rc != 0:
        return rc
    return compile_tree(space, consumer_tree, env, config)
