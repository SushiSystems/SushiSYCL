# test_bench.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of `sy bench`: the programs it runs and the tree it reads."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushisycl.services import bench as bench_service
from sushisycl.services.build_type import BuildType

pytestmark = pytest.mark.medium


def test_bench_runs_every_benchmark_program_in_name_order(project):
    project.configure_tree("Release")
    folder = project.tree_of("Release") / "benchmarks" / "Release"
    folder.mkdir(parents=True)
    for name in ("sy_bench_launch.exe", "sy_bench_events.exe", "sy_version_tests.exe"):
        (folder / name).write_text("", encoding="utf-8")

    assert bench_service.bench(workspace=project.workspace) == 0

    assert [Path(command[0]).name for command in project.commands] == [
        "sy_bench_events.exe", "sy_bench_launch.exe"]


def test_bench_without_a_benchmark_program_fails_and_says_so(project):
    assert bench_service.bench(workspace=project.workspace) == 1

    (message,) = project.console.texts("error")
    assert "sy build --benchmarks --type release" in message and project.commands == []


def test_bench_runs_the_program_of_a_scenario_with_its_options(project):
    tree = project.configure_tree("Release")
    for name in ("sy_bench_launch.exe", "sy_bench_launch.pdb", "sy_queues_tests.exe"):
        (tree / name).write_text("", encoding="utf-8")

    assert bench_service.bench(scenario="launch", options=["--samples", "50"],
                               workspace=project.workspace) == 0

    (command,) = project.commands
    assert Path(command[0]).name == "sy_bench_launch.exe"
    assert command[1:] == ["--samples", "50"]


def test_bench_names_the_scenario_it_cannot_find(project):
    project.configure_tree("Release")

    assert bench_service.bench(scenario="lunch", workspace=project.workspace) == 1

    (message,) = project.console.texts("error")
    assert "no benchmark lunch" in message and project.commands == []


def test_bench_refuses_options_without_a_scenario(project):
    project.configure_tree("Release")

    assert bench_service.bench(options=["--samples", "50"], workspace=project.workspace) == 2

    assert project.commands == []


def test_bench_looks_in_the_release_tree_unless_told_another(project):
    folder = project.configure_tree("Debug") / "benchmarks" / "Debug"
    folder.mkdir(parents=True)
    (folder / "sy_bench_launch.exe").write_text("", encoding="utf-8")

    assert bench_service.bench(workspace=project.workspace) == 1
    assert bench_service.bench(BuildType.DEBUG, workspace=project.workspace) == 0
