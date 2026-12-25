# test_packages.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests that `sy` links SushiLog as a package and that programs find its shared library.

Every test runs against the `project` fixture, whose packages come from memory.
"""

from __future__ import annotations

import os

import pytest

from sushisycl.services import build as build_service
from sushisycl.services.build_type import BuildType
from sushisycl.services.sanitizer import Sanitizer

pytestmark = pytest.mark.medium


def test_a_configure_names_the_package_files_of_sushilog(project):
    assert build_service.build(workspace=project.workspace) == 0

    assert f"-DSushiLog_DIR={project.packages.config_dir}" in project.commands[0]


@pytest.mark.parametrize("build_type, sanitizer, expected", [
    (BuildType.DEBUG, None, "release"),
    (BuildType.RELEASE, None, "release"),
    (BuildType.RELWITHDEBINFO, None, "relwithdebinfo"),
    (BuildType.RELWITHDEBINFO, Sanitizer.THREAD, "release"),
])
def test_the_packages_are_built_by_the_compiler_of_the_tree(project, build_type, sanitizer,
                                                            expected):
    assert build_service.build(build_type, sanitizer=sanitizer,
                               workspace=project.workspace) == 0

    assert project.packages.asked == [(expected, "clang++")]


def test_a_configured_tree_still_chooses_its_packages(project):
    project.configure_tree("Debug")

    assert build_service.build(workspace=project.workspace) == 0

    assert len(project.packages.asked) == 1


def test_a_package_that_cannot_be_built_ends_the_build_with_its_reason(project):
    project.packages.problem = "SushiLog v0.5.3 is not fetched; run sy setup."

    assert build_service.build(workspace=project.workspace) == 1

    assert project.commands == []
    assert project.console.texts("error") == [project.packages.problem]


def test_the_programs_of_a_tree_find_the_shared_libraries_it_linked(project):
    assert build_service.build(workspace=project.workspace) == 0

    variable = "PATH" if project.workspace.config.is_windows else "LD_LIBRARY_PATH"
    env = project.workspace.build_env(project.tree_of())
    assert env[variable].split(os.pathsep)[0] == project.packages.run_dir
