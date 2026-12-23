# test_layering_table.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests that the tiers and edges in cmake/SushiSYCLTiers.cmake match the checker's copy."""

from __future__ import annotations

import importlib.util
import re
import unittest
from pathlib import Path
from types import ModuleType

K_REPOSITORY = Path(__file__).resolve().parents[2]
K_CMAKE_TIERS = K_REPOSITORY / "cmake" / "SushiSYCLTiers.cmake"
K_SETTINGS = K_REPOSITORY / "tools" / "settings.py"
K_TIER_LIST = re.compile(r"set\(SUSHISYCL_TIER_ORDER([^)]*)\)")
K_EDGE_LIST = re.compile(r"set\(SUSHISYCL_SAME_TIER_EDGES([^)]*)\)")


def cmake_tier_order(text: str) -> tuple[str, ...]:
    """Returns the tier names the CMake table lists, lowest first.

    Raises:
        AssertionError: the text holds no SUSHISYCL_TIER_ORDER list.
    """
    match = K_TIER_LIST.search(text)
    if match is None:
        raise AssertionError("cmake/SushiSYCLTiers.cmake has no SUSHISYCL_TIER_ORDER list")
    return tuple(match.group(1).split())


def cmake_same_tier_edges(text: str) -> frozenset[tuple[str, str]]:
    """Returns the consumer and dependency pairs the CMake table lists.

    Raises:
        AssertionError: the text holds no SUSHISYCL_SAME_TIER_EDGES list, or an odd one.
    """
    match = K_EDGE_LIST.search(text)
    if match is None:
        raise AssertionError("cmake/SushiSYCLTiers.cmake has no SUSHISYCL_SAME_TIER_EDGES list")
    names = match.group(1).split()
    if len(names) % 2 != 0:
        raise AssertionError("SUSHISYCL_SAME_TIER_EDGES names a consumer without a dependency")
    return frozenset(zip(names[::2], names[1::2]))


def load_settings(path: Path) -> ModuleType:
    """Returns the settings file at *path*, loaded as a module, as the layering checker reads it."""
    spec = importlib.util.spec_from_file_location("sushisycl_tools_settings", path)
    if spec is None or spec.loader is None:
        raise AssertionError(f"{path} cannot be loaded as a module")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class CmakeTierOrderTest(unittest.TestCase):
    """Reads the tier list out of the text of the CMake table."""

    K_TEST_SIZE = "small"

    def test_the_list_is_read_in_the_order_it_is_written(self) -> None:
        """The names between the parentheses come back lowest first."""
        text = "# tiers\nset(SUSHISYCL_TIER_ORDER\n    foundation\n    capture\n    tools)\n"
        self.assertEqual(cmake_tier_order(text), ("foundation", "capture", "tools"))

    def test_a_table_without_the_list_is_refused(self) -> None:
        """A text that holds no SUSHISYCL_TIER_ORDER list raises."""
        with self.assertRaises(AssertionError):
            cmake_tier_order("set(OTHER a b)\n")


class CmakeSameTierEdgesTest(unittest.TestCase):
    """Reads the edges between modules of one tier out of the text of the CMake table."""

    K_TEST_SIZE = "small"

    def test_the_list_is_read_as_pairs(self) -> None:
        """Each consumer comes back with the dependency beside it."""
        text = "set(SUSHISYCL_SAME_TIER_EDGES\n    a b\n    a c)\n"
        self.assertEqual(cmake_same_tier_edges(text), {("a", "b"), ("a", "c")})

    def test_a_name_without_a_partner_is_refused(self) -> None:
        """A list of three names raises."""
        with self.assertRaises(AssertionError):
            cmake_same_tier_edges("set(SUSHISYCL_SAME_TIER_EDGES a b c)")


class LayeringTableTest(unittest.TestCase):
    """Pins the tier order and the edges inside a tier to one value in two places."""

    K_TEST_SIZE = "medium"

    def test_checker_order_matches_cmake_table(self) -> None:
        """K_TIER_ORDER of tools/settings.py names the CMake table's tiers in the same order."""
        cmake_order = cmake_tier_order(K_CMAKE_TIERS.read_text(encoding="utf-8"))
        self.assertEqual(cmake_order, load_settings(K_SETTINGS).K_TIER_ORDER)

    def test_checker_edges_match_cmake_table(self) -> None:
        """K_SAME_TIER_EDGES of tools/settings.py holds the CMake table's edges."""
        edges = cmake_same_tier_edges(K_CMAKE_TIERS.read_text(encoding="utf-8"))
        self.assertEqual(edges, load_settings(K_SETTINGS).K_SAME_TIER_EDGES)


if __name__ == "__main__":
    unittest.main()
