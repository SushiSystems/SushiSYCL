# test_conformance_report.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Tests of the reader of SYCL-CTS's results: the summary line and the device of each program."""

from __future__ import annotations

import pytest

from sushisycl.services.conformance_report import CategoryResult, read_results

pytestmark = pytest.mark.medium

K_JUNIT = """<?xml version="1.0" encoding="UTF-8"?>
<testsuite name="(empty)" tests="2" failures="1">
  <testcase name="test_buffer" status="run">
    <system-out>Randomness seeded to: 1
=====
All tests passed (40614 assertions in 13 test cases)
</system-out>
  </testcase>
  <testcase name="test_buffer.nvidia" status="fail">
    <system-out>x.cpp(3): FAILED:
test cases:   80 |   59 passed | 21 failed
assertions: 1983 | 1941 passed | 42 failed
</system-out>
  </testcase>
</testsuite>
"""


def test_a_result_names_the_device_and_the_last_line_of_its_own_program(tmp_path):
    (tmp_path / "run.xml").write_text(K_JUNIT, encoding="utf-8")
    (tmp_path / "test_buffer.info").write_text('{"device-name": "A host"}', encoding="utf-8")
    (tmp_path / "test_buffer.nvidia.info").write_text('{"device-name": "A GPU"}', encoding="utf-8")

    results = read_results(tmp_path / "run.xml", tmp_path)

    assert [result.line() for result in results] == [
        "test_buffer on A host: All tests passed (40614 assertions in 13 test cases)",
        "test_buffer.nvidia on A GPU: test cases:   80 |   59 passed | 21 failed",
    ]
    assert all(result.is_complete for result in results)


@pytest.mark.parametrize("info", [None, "", "{}", "not json"])
def test_a_program_that_wrote_no_device_is_not_complete(tmp_path, info):
    (tmp_path / "run.xml").write_text(K_JUNIT, encoding="utf-8")
    if info is not None:
        (tmp_path / "test_buffer.info").write_text(info, encoding="utf-8")

    result = read_results(tmp_path / "run.xml", tmp_path)[0]

    assert result.device == ""
    assert not result.is_complete


def test_a_program_without_a_summary_is_not_complete():
    assert not CategoryResult("test_buffer", "A host", "").is_complete


def test_a_run_that_wrote_no_file_has_no_result(tmp_path):
    assert read_results(tmp_path / "run.xml", tmp_path) == []
