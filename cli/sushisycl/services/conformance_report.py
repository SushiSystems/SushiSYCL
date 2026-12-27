# conformance_report.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Reads what the programs of SYCL-CTS reported: the device each ran on and the cases it passed."""

from __future__ import annotations

import json
import re
import xml.etree.ElementTree as ElementTree
from dataclasses import dataclass
from pathlib import Path

#: The last line of a Catch2 program, with and without a failure.
_SUMMARY = re.compile(r"^(?:All tests passed \(.*\)|test cases:.*)$", re.MULTILINE)


@dataclass(frozen=True)
class CategoryResult:
    """Holds what one program of the suite reported.

    Attributes:
        name: The name of its test.
        device: The name of the device it ran on; empty when it named none.
        summary: The line Catch2 ends with; empty when it printed none.
    """

    name: str
    device: str
    summary: str

    @property
    def is_complete(self) -> bool:
        """Returns whether the program named its device and reached its summary."""
        return bool(self.device and self.summary)

    def line(self) -> str:
        """Returns the result as one line."""
        return (f"{self.name} on {self.device or 'an unknown device'}: "
                f"{self.summary or 'no summary'}")


def read_results(junit: Path, device_folder: Path) -> list[CategoryResult]:
    """Returns the result of each test CTest wrote to *junit*, in its order.

    Args:
        junit: The JUnit file of the run; a missing one holds no result.
        device_folder: Where each program wrote its device to `<test>.info`.
    """
    if not junit.is_file():
        return []
    return [CategoryResult(case.get("name", ""),
                           _device_name(device_folder / f"{case.get('name', '')}.info"),
                           _summary(case.findtext("system-out", "")))
            for case in ElementTree.parse(junit).getroot().iter("testcase")]


def _summary(output: str) -> str:
    """Returns the last summary line of a program's *output*, or an empty text."""
    found = _SUMMARY.findall(output.replace("\r\n", "\n"))
    return found[-1] if found else ""


def _device_name(path: Path) -> str:
    """Returns the device name in the file the suite's --info-dump wrote, or an empty text."""
    try:
        return str(json.loads(path.read_text(encoding="utf-8")).get("device-name", ""))
    except (OSError, ValueError):
        return ""
