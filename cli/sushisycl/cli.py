# cli.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Declares the commands of `sy`, the SushiSYCL developer CLI.

A thin Typer layer: each command parses its arguments and hands them to its module of
``sushisycl.services``, with the context object as its workspace; `sy` leaves the object
unset, so the service works on the checkout it runs in. The root options, the `docs` group
and the entry point come from sushicore.
"""

from __future__ import annotations

from typing import Any, Optional

import typer
from sushicore.clean_command import register_clean_command
from sushicore.command_surface import (K_KEEP_GOING_HELP, register_devices_command,
                                       register_records_commands)
from sushicore.docs_bundle import register_docs_commands
from sushicore.entry import run as run_app
from sushicore.machine_device_chooser import machine_device_chooser
from sushicore.provision.commands import ModuleProvision, register_provision_commands
from sushicore.provision.package_command import register_package_command
from sushicore.root_options import register_root_options
from sushicore.run_options import list_all_option, pick_option
from sushicore.testing import (TestLabel, all_option, filter_option, jobs_option, label_option,
                               repeat_option)
from sushicore.typer_help import help_group

from . import console
from .config import PROFILE, find_project_root, load_config
from .services import bench as bench_service
from .services import build as build_service
from .services import build_trees as build_trees_service
from .services import check as check_service
from .services import clean_target as clean_target_service
from .services import conformance as conformance_service
from .services import run as run_service
from .services import testing as testing_service
from .services.build_type import BuildType
from .services.sanitizer import Sanitizer

K_PROGRAM = "sy"
K_DISTRIBUTION = "sushisycl-cli"
K_PANEL = "Build"
K_ENVIRONMENT_PANEL = "Environment"

K_TYPE_HELP = ("Build type: debug | release | relwithdebinfo. Defaults to debug. "
               "Each type has its own tree.")
K_BENCH_TYPE_HELP = ("Build type of the programs: debug | release | relwithdebinfo. "
                     "Defaults to release, the type that ships.")

K_CONFORMANCE_TYPE_HELP = ("Build type of the tree to test: debug | release | relwithdebinfo. "
                           "Defaults to release.")

_help_group = help_group(console.current)

app = typer.Typer(
    name=K_PROGRAM,
    cls=_help_group,
    help="SushiSYCL developer CLI: build, test, bench and check SushiSYCL.",
    no_args_is_help=True,
    add_completion=False,
    rich_markup_mode="rich",
)


def _type_option(help: str = K_TYPE_HELP) -> Any:
    """Returns the default of a `--type/-t` parameter whose help reads *help*."""
    return typer.Option(None, "--type", "-t", case_sensitive=False, help=help)


def _sanitize_option() -> Any:
    """Returns the default of a `--sanitize` parameter."""
    return typer.Option(None, "--sanitize", case_sensitive=False,
                        help="Sanitizer build in its own tree: address (ASan and UBSan) | "
                             "thread (TSan).")


def _build_dir_option() -> Any:
    """Returns the default of a `--build-dir` parameter."""
    return typer.Option(None, "--build-dir", metavar="PATH",
                        help="Build in this tree, below the checkout, instead of build/default-<type>/.")


def _lean_option() -> Any:
    """Returns the default of a `--lean` parameter."""
    return typer.Option(False, "--lean",
                        help="Build no tests, applications or benchmarks; what a consumer's "
                             "package build of SushiSYCL uses.")


@app.command(
    "build",
    rich_help_panel=K_PANEL,
    epilog="sy build\n"
           "sy build --type release  # In build/default-release/\n"
           "sy build --benchmarks --type release  # Also build the benchmark programs\n"
           "sy build --sanitize address  # ASan and UBSan, in build/asan-debug/\n"
           "sy build --keep-going  # Show the errors of independent sources in one run\n"
           "sy build --report  # Also time the edges and the memory the build used\n"
           "sy build --build-dir build/pkg-x --lean  # What a consumer's package build runs",
)
def build(
    ctx: typer.Context,
    type: Optional[BuildType] = _type_option(),
    define: Optional[list[str]] = typer.Option(
        None, "--define", "-D", metavar="VAR=VALUE",
        help="Pass a CMake cache variable; a configured tree reconfigures. Repeatable."),
    sanitize: Optional[Sanitizer] = _sanitize_option(),
    benchmarks: Optional[bool] = typer.Option(
        None, "--benchmarks/--no-benchmarks",
        help="Build the benchmark programs beside the tests, or stop building them. "
             "When omitted the tree keeps its setting."),
    build_dir: Optional[str] = _build_dir_option(),
    lean: bool = _lean_option(),
    keep_going: bool = typer.Option(False, "--keep-going", help=K_KEEP_GOING_HELP),
    report: bool = typer.Option(
        False, "--report",
        help="Print the edges, times and memory of this build and write build_report.json "
             "into the tree."),
) -> None:
    """Configure when needed, then build the library and the tests."""
    raise typer.Exit(build_service.build(type, defines=define or (),
                                         sanitizer=sanitize, benchmarks=benchmarks,
                                         lean=lean, tree_path=build_dir,
                                         keep_going=keep_going, report=report,
                                         workspace=ctx.obj))


@app.command(
    "test",
    rich_help_panel=K_PANEL,
    epilog="sy test  # Small and medium\n"
           "sy test --label small --label medium  # What a pull request runs\n"
           "sy test --all  # Every size, the large tests included\n"
           "sy test --filter 'Small_Version.*' --jobs 4\n"
           "sy test --package  # Also build tests/package/ against the install",
)
def test(
    ctx: typer.Context,
    type: Optional[BuildType] = _type_option(),
    label: Optional[list[TestLabel]] = label_option(),
    filter: Optional[str] = filter_option(),
    repeat: int = repeat_option(),
    jobs: Optional[int] = jobs_option(),
    all_sizes: bool = all_option(),
    sanitize: Optional[Sanitizer] = _sanitize_option(),
    package: bool = typer.Option(
        False, "--package",
        help="Install the tree, build tests/package/ against it and run its test."),
) -> None:
    """Build when needed, then run the tests of the sizes and the filter, then print the budget line."""
    raise typer.Exit(testing_service.test(type, label or (), filter=filter,
                                          sanitizer=sanitize, jobs=jobs, package=package,
                                          repeat=repeat, every_size=all_sizes,
                                          workspace=ctx.obj))


@app.command(
    "bench",
    rich_help_panel=K_PANEL,
    context_settings={"allow_extra_args": True, "ignore_unknown_options": True},
    epilog="sy build --benchmarks --type release\n"
           "sy bench  # Every benchmark of a module, in name order\n"
           "sy bench launch -- --samples 50  # One of applications/benchmarks, with its options",
)
def bench(
    ctx: typer.Context,
    scenario: Optional[str] = typer.Argument(
        None, help="A folder of applications/benchmarks. Without one, every benchmark of a "
                   "module runs."),
    type: Optional[BuildType] = _type_option(K_BENCH_TYPE_HELP),
) -> None:
    """Run the built benchmark programs. Args after `--` are forwarded to a scenario.

    A benchmark measures and does not pass or fail, so it is not a test. Build the programs
    with sy build --benchmarks --type release first; bench runs the release ones.
    """
    raise typer.Exit(bench_service.bench(type, scenario, list(ctx.args), workspace=ctx.obj))


@app.command(
    "conformance",
    rich_help_panel=K_PANEL,
    epilog="sy build --type release\n"
           "sy conformance  # On the host device\n"
           "sy conformance -D SY_GPU_TARGETS=nvidia_gpu_sm_86  # Also on that GPU",
)
def conformance(
    ctx: typer.Context,
    type: Optional[BuildType] = _type_option(K_CONFORMANCE_TYPE_HELP),
    define: Optional[list[str]] = typer.Option(
        None, "--define", "-D", metavar="VAR=VALUE",
        help="Pass a CMake cache variable to tests/package/conformance, such as SY_GPU_TARGETS. "
             "Repeatable."),
) -> None:
    """Run the buffer and accessor categories of Khronos's SYCL-CTS against a built tree.

    The first run fetches the suite at the commit tests/package/conformance pins. Each category prints the
    device it ran on and the cases it passed.
    """
    raise typer.Exit(conformance_service.conformance(type, define or (), workspace=ctx.obj))


register_clean_command(
    app, lambda ctx: clean_target_service.clean_target(ctx.obj), program=K_PROGRAM, panel=K_PANEL,
    names={None: build_trees_service.K_TREE_NAME[None],
           **{sanitizer.value: name for sanitizer, name in build_trees_service.K_TREE_NAME.items()
              if sanitizer is not None}},
    build_types=[build_type.value for build_type in BuildType])


@app.command(
    "run",
    rich_help_panel=K_PANEL,
    epilog="sy run  # Pick an example from a list\n"
           "sy run sy_version_tests\n"
           "sy run --pick --all  # Pick from every program, tests and benchmarks included\n"
           "sy run sy_version_tests -- --gtest_filter='Small_Version.*'  # Flags after -- go to it",
    context_settings={"allow_extra_args": True, "ignore_unknown_options": True},
)
def run(
    ctx: typer.Context,
    target: Optional[str] = typer.Argument(
        None, help="Program name to run (exact, then substring match). Without one, the pick runs."),
    pick: bool = pick_option(),
    list_all: bool = list_all_option(),
    type: Optional[BuildType] = _type_option(),
    sanitize: Optional[Sanitizer] = _sanitize_option(),
) -> None:
    """Run a built program. Args after `--` are forwarded to it."""
    raise typer.Exit(run_service.run(target, pick, list_all, list(ctx.args), type, sanitize,
                                     workspace=ctx.obj))


@app.command(
    "check",
    rich_help_panel=K_PANEL,
    epilog="sy check\n"
           "sy check --report  # Counts per rule, without failing\n"
           "sy check --rule rule_console_output  # One rule",
)
def check(
    ctx: typer.Context,
    report: bool = typer.Option(False, "--report", "-r", help="Report counts without failing."),
    rule: Optional[str] = typer.Option(None, "--rule", help="Run only this rule."),
) -> None:
    """Run every checker and the checker tests through `python -m sushicore.tools check`."""
    raise typer.Exit(check_service.check(report=report, rule=rule, workspace=ctx.obj))




def _module_provision(panel: str) -> ModuleProvision:
    """Returns what `sy` hands sushicore's shared commands, listed under the help panel *panel*."""
    return ModuleProvision(
        profile=PROFILE,
        project_root=find_project_root,
        load_config=load_config,
        console=console.current,
        panel=panel,
    )


register_package_command(app, _module_provision(K_PANEL))
register_provision_commands(app, _module_provision(K_ENVIRONMENT_PANEL))
register_devices_command(app, machine_device_chooser(K_PROGRAM, console, setup=""),
                         program=K_PROGRAM, panel=K_ENVIRONMENT_PANEL)

register_docs_commands(
    app,
    program=K_PROGRAM,
    panel=K_PANEL,
    project_root=find_project_root,
    report=lambda line: console.success(line),
    group_cls=_help_group,
)
register_records_commands(
    app,
    program=K_PROGRAM,
    project_root=find_project_root,
    group_cls=_help_group,
)

register_root_options(app, distribution=K_DISTRIBUTION)


def _report_error(message: str) -> None:
    """Prints one error line through the console, which is built only at this call."""
    console.error(message)


def main() -> None:
    """Runs `sy` and exits; a failure sushicore reports becomes one line and exit code 1."""
    run_app(app, _report_error)


if __name__ == "__main__":
    main()
