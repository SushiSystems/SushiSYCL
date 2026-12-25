# sanitizer.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Names the sanitizer builds `sy build --sanitize` accepts."""

from __future__ import annotations

import enum


class Sanitizer(str, enum.Enum):
    """Names the sanitizer builds `--sanitize` accepts; each is an SY_SANITIZE value."""

    ADDRESS = "address"
    THREAD = "thread"
