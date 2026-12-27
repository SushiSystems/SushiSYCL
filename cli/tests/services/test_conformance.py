# test_conformance.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sy conformance`: what it installs, builds and runs, and when it fails."""

from __future__ import annotations

from dataclasses import replace
from pathlib import Path

import pytest
from command_lines import is_compile, value_after

from sushisycl.services import conformance as conformance_service

pytestmark = pytest.mark.medium

K_JUNIT = ('<testsuite><testcase name="test_buffer"><system-out>'
           "All tests passed (2 assertions in 1 test case)</system-out></testcase></testsuite>")


class SuiteRunner:
    """Hands each command to a recording runner, and writes the files a run of the suite leaves."""

    def __init__(self, runner, junit: str | None = K_JUNIT) -> None:
        self._runner, self._junit = runner, junit

    def __getattr__(self, name):
        return getattr(self._runner, name)

    def run_drained(self, cmd, cwd, env=None, **options) -> int:
        if "--output-junit" in cmd and self._junit is not None:
            junit = Path(value_after(cmd, "--output-junit"))
            junit.write_text(self._junit, encoding="utf-8")
            (junit.parent / "test_buffer.info").write_text('{"device-name": "A host"}',
                                                           encoding="utf-8")
        return self._runner.run_drained(cmd, cwd, env, **options)


def _run(project, junit: str | None = K_JUNIT, **arguments) -> int:
    """Runs the service in *project*, whose release tree holds the folder CTest writes to."""
    tree = project.configure_tree("Release")
    (tree / "conformance" / "Testing").mkdir(parents=True, exist_ok=True)
    workspace = replace(project.workspace, runner=SuiteRunner(project.runner, junit))
    return conformance_service.conformance(workspace=workspace, **arguments)


def test_conformance_installs_the_release_tree_and_builds_the_suite_against_it(project):
    assert _run(project, defines=("SY_GPU_TARGETS=nvidia_gpu_sm_86",)) == 0

    install, configure, compile_, ctest = project.commands
    assert Path(value_after(install, "--install")).name == "default-release"
    assert Path(value_after(configure, "-S")) == project.root / "tests" / "package" / "conformance"
    assert f"-DCMAKE_PREFIX_PATH={value_after(install, '--prefix')}" in configure
    assert "-DSY_GPU_TARGETS=nvidia_gpu_sm_86" in configure
    assert is_compile(compile_)
    assert Path(value_after(ctest, "--test-dir")).name == "conformance"


def test_conformance_prints_the_device_and_the_cases_of_each_category(project):
    assert _run(project) == 0

    assert ("test_buffer on A host: All tests passed (2 assertions in 1 test case)"
            in project.console.texts("info"))


def test_conformance_without_a_built_tree_names_the_build(project):
    assert conformance_service.conformance(workspace=project.workspace) == 1

    assert project.commands == []
    assert "sy build --type release" in project.console.texts("error")[0]


@pytest.mark.parametrize("junit", [None, "<testsuite/>",
                                   '<testsuite><testcase name="test_buffer"/></testsuite>'])
def test_a_run_that_leaves_no_complete_result_fails(project, junit):
    assert _run(project, junit) == 1


def test_a_result_of_an_earlier_run_does_not_count(project):
    testing = project.tree_of("Release") / "conformance" / "Testing"
    testing.mkdir(parents=True)
    (testing / "conformance.xml").write_text(K_JUNIT, encoding="utf-8")
    (testing / "test_buffer.info").write_text('{"device-name": "A host"}', encoding="utf-8")

    assert _run(project, junit=None) == 1


def test_a_failing_category_fails_the_command(project):
    project.runner.script(0).script(0).script(0).script(8)

    assert _run(project) == 8
