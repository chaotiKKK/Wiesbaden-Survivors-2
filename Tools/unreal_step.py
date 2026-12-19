r"""Run an Unreal build step and survive the global UnrealBuildTool mutex.

`Build.bat` accepts `-WaitMutex`, but `RunUAT.bat BuildCookRun` forwards the
build to UnrealBuildTool without waiting.  When another Unreal project is
building on the same machine, UBT aborts with

    A conflicting instance of Global\\UnrealBuildTool_Mutex_<hash> is already running.
    Result: Failed (ConflictingInstance)
    AutomationTool exiting with ExitCode=10 (Error_SDKNotFound)

The `Error_SDKNotFound` name is the AutomationTool's generic exit-code label and
is wrong for this case.  This module classifies the output properly, waits a
bounded amount of time and retries the step.  When the budget runs out the step
still fails hard - with the mutex / foreign-build cause, never with an SDK claim.

A whole `BuildCookRun` can also lose against the global AutomationTool singleton
when any other Unreal build is cooking or packaging on this machine:

    Unhandled exception: System.Exception: A conflicting instance of AutomationTool
    is already running. Current location: ...\AutomationTool.dll

That is the same kind of transient, foreign-build conflict (never an error in this
project), so it is classified, waited for and retried the same way - a release
cook must not fail merely because an unrelated build is running.

Output is streamed: every line is written to the step log and printed as it
arrives, so a long cook is never silent and memory does not grow with the log.
Only the marker/error lines and the last lines are kept for classification.

Success stays strict: exit code 0, a real success marker (`BUILD SUCCESSFUL` or
`Result: Succeeded`) *and* no failure banner (`BUILD FAILED`, `Result: Failed`,
non-zero `AutomationTool exiting with ExitCode=`).  A step that never saw a
mutex conflict is never retried, so a normal run costs nothing.
"""
from __future__ import annotations

import re
import subprocess
import sys
import time
from collections import deque
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Deque, List, Optional, Sequence, Tuple

MUTEX_MARKERS = (
    "conflicting instance of global",
    "failed (conflictinginstance)",
    "conflictinginstance",
    "a conflicting instance of automationtool is already running",
)

MUTEX_CAUSE = (
    "another UnrealBuildTool instance holds the global UnrealBuildTool mutex "
    "(a different Unreal project is building on this machine)"
)

UAT_SINGLETON_MARKER = "a conflicting instance of automationtool is already running"
UAT_CAUSE = (
    "another Unreal build is running on this machine: its AutomationTool holds the "
    "global UAT singleton (a different Unreal project is cooking or packaging)"
)

FAILURE_BANNER = re.compile(
    r"BUILD FAILED|Result: Failed|AutomationTool exiting with ExitCode=(?!0\b)\d+",
    re.IGNORECASE,
)

# A step only counts as passed when it says so itself: Build.bat ends with
# "Result: Succeeded", RunUAT BuildCookRun with "BUILD SUCCESSFUL".
SUCCESS_MARKERS = ("build successful", "result: succeeded")

# Lines kept for classification when the step produces output for minutes.
INTERESTING_LINE = re.compile(
    r"error|fail|succeed|successful|conflict|mutex|exitcode", re.IGNORECASE)
MAX_MARKER_LINES = 2000
TAIL_LINES = 40

Runner = Callable[[Sequence[str], Path], Tuple[int, str]]


@dataclass
class StepResult:
    status: str  # "passed" | "failed" | "mutex-timeout"
    attempts: int
    returncode: int
    output: str
    waited_seconds: float
    log_path: Optional[Path] = None
    cause: str = ""

    @property
    def ok(self) -> bool:
        return self.status == "passed"


def is_mutex_conflict(output: str) -> bool:
    lowered = output.lower()
    return any(marker in lowered for marker in MUTEX_MARKERS)


def is_uat_singleton_conflict(output: str) -> bool:
    return UAT_SINGLETON_MARKER in output.lower()


def conflict_cause(output: str) -> str:
    """Name the lock that was actually held, not a generic build claim."""
    return UAT_CAUSE if is_uat_singleton_conflict(output) else MUTEX_CAUSE


def conflict_label(output: str) -> str:
    return "AutomationTool singleton" if is_uat_singleton_conflict(output) else "UnrealBuildTool mutex"


def has_failure_banner(output: str) -> bool:
    return bool(FAILURE_BANNER.search(output))


def has_success_marker(output: str) -> bool:
    lowered = output.lower()
    return any(marker in lowered for marker in SUCCESS_MARKERS)


def describe_failure(result: StepResult) -> str:
    """The cause to show the user; never repeats AutomationTool's SDK label."""
    if result.status == "mutex-timeout":
        return (
            "%s; gave up after %.0fs and %d attempt(s). Close or finish the other "
            "Unreal build and rerun the step."
            % (conflict_cause(result.output), result.waited_seconds, result.attempts)
        )
    if is_mutex_conflict(result.output):
        return conflict_cause(result.output)
    # Prefer a real compiler/tool error over a generic "Result: Failed (...)"
    # banner, which also contains the word "error" in some exit-code names.
    precise = [
        line.strip()
        for line in result.output.splitlines()
        if re.search(r"error [A-Z]{1,4}\d+|: fatal error|error:", line)
    ]
    if result.returncode == 0:
        return ("exit code 0 but the step printed no success marker (%s), so it is not "
                 "treated as passed" % " / ".join(SUCCESS_MARKERS))
    errors = precise or [line.strip() for line in result.output.splitlines() if "error" in line.lower()]
    if not errors:
        errors = [line.strip() for line in result.output.splitlines() if "failed" in line.lower()]
    detail = errors[-1] if errors else "no error line in the log"
    return "exit code %d: %s" % (result.returncode, detail)


def build_argv(command: Sequence[str]) -> List[str]:
    """Make a batch step runnable: Windows CreateProcess cannot start a .bat.

    `Build.bat` and `RunUAT.bat` are batch files, so they are handed to
    `cmd /c`; everything else runs as-is.
    """
    argv = [str(part) for part in command]
    if argv and Path(argv[0]).suffix.lower() in (".bat", ".cmd"):
        return ["cmd", "/c"] + argv
    return argv


def run_command(command: Sequence[str], log_path: Path) -> Tuple[int, str]:
    """Run `command`, streaming every line to `log_path` and stdout.

    Returns (exit code, analysis text). The log receives the complete output of
    this attempt - it is flushed line by line, so a running step is observable -
    while the returned text is bounded to the marker/error lines plus the last
    lines, which is all the classification needs.

    Each attempt is classified on its own output, so a failure banner from an
    earlier attempt can never make a later successful attempt look failed; the
    log keeps every attempt for diagnosis.
    """
    log_path = Path(log_path)
    log_path.parent.mkdir(parents=True, exist_ok=True)
    interesting: List[str] = []
    tail: Deque[str] = deque(maxlen=TAIL_LINES)

    with log_path.open("a", encoding="utf-8", errors="replace") as log:
        log.write("===== attempt %s =====\n" % time.strftime("%Y-%m-%d %H:%M:%S"))
        log.flush()
        process = subprocess.Popen(
            build_argv(command),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            errors="replace",
            bufsize=1,
        )
        assert process.stdout is not None
        for line in process.stdout:
            log.write(line)
            log.flush()
            tail.append(line)
            if INTERESTING_LINE.search(line) and len(interesting) < MAX_MARKER_LINES:
                interesting.append(line)
            sys.stdout.write(line)
            sys.stdout.flush()
        process.stdout.close()
        returncode = process.wait()

    return returncode, "".join(interesting) + "".join(tail)


def run_step(command: Sequence[str],
             log_path: Path,
             budget_seconds: float = 900.0,
             first_delay: float = 30.0,
             max_delay: float = 120.0,
             max_attempts: int = 8,
             sleep: Callable[[float], None] = time.sleep,
             runner: Runner = run_command,
             echo: Callable[[str], None] = print) -> StepResult:
    """Run one build step, retrying only on a UBT mutex conflict."""
    attempts = 0
    waited = 0.0
    returncode = 1
    output = ""
    try:
        Path(log_path).unlink()
    except OSError:
        pass

    while True:
        attempts += 1
        returncode, output = runner(command, log_path)
        if returncode == 0 and not has_failure_banner(output) and has_success_marker(output):
            return StepResult("passed", attempts, returncode, output, waited, Path(log_path))

        if not is_mutex_conflict(output):
            return StepResult("failed", attempts, returncode, output, waited,
                              Path(log_path), describe_failure(
                                  StepResult("failed", attempts, returncode, output, waited)))

        delay = min(first_delay * (2 ** (attempts - 1)), max_delay)
        # The attempt cap keeps a zero-delay or zero-budget configuration from
        # spinning forever; the time budget is the normal stop condition.
        if waited + delay > budget_seconds or attempts >= max_attempts:
            return StepResult("mutex-timeout", attempts, returncode, output, waited, Path(log_path),
                              "%s; gave up after %.0fs and %d attempt(s). Close or finish the "
                              "other Unreal build and rerun the step."
                              % (conflict_cause(output), waited, attempts))

        echo("WAIT  %s is held by another build; retrying in %.0fs "
             "(attempt %d done, %.0fs of %.0fs budget used)"
             % (conflict_label(output), delay, attempts, waited, budget_seconds))
        sleep(delay)
        waited += delay


def format_result(label: str, result: StepResult) -> str:
    """One-line verdict for a step, including the retry cost."""
    if result.ok:
        return "PASS  %s  (exit 0, %d attempt(s), waited %.0fs)" % (
            label, result.attempts, result.waited_seconds)
    return "FAIL  %s  (exit %d, %d attempt(s), waited %.0fs)\n      cause: %s\n      log:   %s" % (
        label, result.returncode, result.attempts, result.waited_seconds,
        describe_failure(result), result.log_path)
