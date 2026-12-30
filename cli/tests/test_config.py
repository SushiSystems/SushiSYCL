# test_config.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests how `sy` picks its compiler and generator, on an in-memory host."""

from __future__ import annotations

from pathlib import Path

import pytest

from sushicore.provision.dependency_home import DependencyHome
from sushicore.provision.toolchains.nvidia_tools import tools_root
from sushicore.provision.toolchains.nvidia_tools_provider import named_nvidia_tools

from sushisycl.config import PROFILE, Config, fetched_nvidia_tools
from sushisycl.host_memory import MemoryHost

K_BOTH_FOUND = MemoryHost(executables={"clang++": "/usr/bin/clang++", "ninja": "/usr/bin/ninja"})
K_NONE_FOUND = MemoryHost()
K_TOOLCHAIN_CLANG = str(Path("/deps/llvm-sycl/bin/clang++"))


@pytest.mark.small
def test_a_pinned_compiler_wins():
    assert Config(cxx="/opt/clang++").resolved_compiler(host=K_BOTH_FOUND) == "/opt/clang++"


@pytest.mark.small
@pytest.mark.parametrize(
    ("stack_cxx", "expected"), [("/stack/clang++", "/stack/clang++"), ("", "/pinned/clang++")])
def test_the_compiler_the_environment_names_outranks_the_pinned_one(stack_cxx, expected):
    cfg = Config(cxx="/pinned/clang++", stack_cxx=stack_cxx)

    assert cfg.resolved_compiler(host=K_BOTH_FOUND) == expected


@pytest.mark.small
def test_without_a_pin_the_clang_on_path_is_used():
    assert Config().resolved_compiler(host=K_BOTH_FOUND) == "/usr/bin/clang++"


@pytest.mark.small
@pytest.mark.parametrize(("pinned", "expected"), [("", K_TOOLCHAIN_CLANG), ("/opt/cxx", "/opt/cxx")])
def test_the_provisioned_toolchain_comes_after_a_pin_and_before_the_path(pinned, expected):
    host = MemoryHost(executables={"clang++": "/usr/bin/clang++",
                                   K_TOOLCHAIN_CLANG: K_TOOLCHAIN_CLANG})

    assert Config(cxx=pinned, llvm_root="/deps/llvm-sycl").resolved_compiler(host=host) == expected


@pytest.mark.small
def test_a_toolchain_without_a_clang_leaves_the_one_on_path():
    cfg = Config(llvm_root="/deps/llvm-sycl")

    assert cfg.resolved_compiler(host=K_BOTH_FOUND) == "/usr/bin/clang++"


@pytest.mark.small
def test_without_any_compiler_cmake_chooses():
    cfg = Config()

    assert cfg.resolved_compiler(host=K_NONE_FOUND) == ""
    assert cfg.resolved_generator(K_NONE_FOUND) == ""


@pytest.mark.small
def test_a_found_compiler_and_ninja_choose_ninja():
    cfg = Config()

    assert cfg.resolved_generator(K_BOTH_FOUND) == "Ninja"
    assert not cfg.is_multi_config(K_BOTH_FOUND)


@pytest.mark.small
def test_a_visual_studio_generator_is_multi_config():
    assert Config(generator="Visual Studio 17 2022").is_multi_config(K_NONE_FOUND)


@pytest.mark.small
def test_the_tools_of_a_gpu_vendor_go_to_the_variable_that_names_them():
    assert Config(nvidia_tools="/opt/cuda").gpu_tools() == {"SY_NVIDIA_TOOLS": "/opt/cuda"}
    assert Config(amd_tools="/opt/rocm/lib/llvm").gpu_tools() == {
        "SY_AMD_TOOLS": "/opt/rocm/lib/llvm"}


@pytest.mark.small
def test_setup_reads_the_named_tools_and_downloads_none():
    assert named_nvidia_tools(Config(nvidia_tools="/opt/cuda")) == "/opt/cuda"


@pytest.mark.small
def test_tools_nobody_named_leave_the_tree_as_it_is():
    assert Config().gpu_tools() == {}


@pytest.mark.medium
def test_the_tools_setup_fetched_are_found_and_a_missing_folder_names_none(tmp_path):
    home = DependencyHome(lambda: tmp_path)
    assert fetched_nvidia_tools(home) == ""
    tools_root(home).mkdir(parents=True)
    assert fetched_nvidia_tools(home) == str(tools_root(home))


@pytest.mark.small
def test_the_variables_of_the_gpu_tools_are_those_the_driver_reads():
    overrides = PROFILE.env_overrides()

    assert (overrides["nvidia_tools"], overrides["amd_tools"]) == (
        "SY_NVIDIA_TOOLS", "SY_AMD_TOOLS")


@pytest.mark.small
def test_the_compiler_and_generator_variables_carry_the_program_name():
    overrides = PROFILE.env_overrides()

    assert (overrides["cxx"], overrides["generator"]) == ("SY_CXX", "SY_CMAKE_GENERATOR")
