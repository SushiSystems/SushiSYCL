# test_header_budget.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests that the headers a kernel needs read only the light headers of the standard library."""

from __future__ import annotations

import re
import unittest
from pathlib import Path

K_REPOSITORY = Path(__file__).resolve().parents[2]
K_INCLUDE = re.compile(r"^#include <([^>]+)>", re.MULTILINE)
K_LIGHT_HEADERS = frozenset({"cmath", "cstddef", "cstdint", "type_traits"})
K_KERNEL_TIERS = ("device", "direct")
K_KERNEL_API_MODULES = (
    "atomics",
    "group_algorithms",
    "index_space",
    "item_shapes",
    "math",
    "vector_types",
)
K_EXEMPT = {"SushiSYCL/vector_types/half_limits.hpp": frozenset({"limits"})}


def read_headers() -> dict[str, Path]:
    """Returns every public header of the repository by the name an include gives it."""
    headers = {}
    for path in sorted((K_REPOSITORY / "modules").glob("*/*/include/**/*.hpp")):
        include_folder = K_REPOSITORY / Path(*path.relative_to(K_REPOSITORY).parts[:4])
        headers[path.relative_to(include_folder).as_posix()] = path
    return headers


def standard_headers_of(name: str, headers: dict[str, Path]) -> dict[str, str]:
    """Returns the outside headers *name* reads, each with a header that includes it."""
    found = {}
    waiting = [name]
    seen = {name}
    while waiting:
        current = waiting.pop()
        for included in K_INCLUDE.findall(headers[current].read_text(encoding="utf-8")):
            if included not in headers:
                found.setdefault(included, current)
            elif included not in seen:
                seen.add(included)
                waiting.append(included)
    return found


def is_for_kernels(path: Path) -> bool:
    """Returns whether a kernel's own code needs the header at *path*."""
    tier, module = path.relative_to(K_REPOSITORY / "modules").parts[:2]
    return tier in K_KERNEL_TIERS or (tier == "api" and module in K_KERNEL_API_MODULES)


class HeaderBudgetTest(unittest.TestCase):
    """Follows the includes of each header, so it needs no compiler."""

    K_TEST_SIZE = "medium"

    def test_kernel_headers_read_light_headers_only(self) -> None:
        """No header of a kernel-side module brings in a costly standard header."""
        headers = read_headers()
        kernel_headers = [name for name, path in headers.items() if is_for_kernels(path)]
        self.assertTrue(kernel_headers)
        for name in kernel_headers:
            with self.subTest(header=name):
                allowed = K_LIGHT_HEADERS | K_EXEMPT.get(name, frozenset())
                found = standard_headers_of(name, headers)
                self.assertEqual({key: found[key] for key in found.keys() - allowed}, {})


if __name__ == "__main__":
    unittest.main()
