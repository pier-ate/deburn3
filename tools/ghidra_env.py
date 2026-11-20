"""Shared PyGhidra setup for project tools.

Paths can be overridden with GHIDRA_INSTALL_DIR and JAVA_HOME. The Ghidra
project lives in build/ghidra/b3.gpr; create and analyse it with:

    python tools/ghidra_env.py import     # import orig/default.xbe (XBE loader) and auto-analyse (~2 min)

Use from other tools:

    from ghidra_env import open_program
    with open_program() as (flat, program):
        fm = program.getFunctionManager()
"""
import contextlib
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
os.environ.setdefault("GHIDRA_INSTALL_DIR", r"C:\Tools\ghidra\ghidra_12.0.3_PUBLIC")
os.environ.setdefault("JAVA_HOME", r"C:\Program Files\Eclipse Adoptium\jdk-21.0.12.101-hotspot")
os.environ["PATH"] = os.path.join(os.environ["JAVA_HOME"], "bin") + os.pathsep + os.environ.get("PATH", "")
PROJECT_DIR = os.path.join(ROOT, "build", "ghidra")
PROJECT_NAME = "b3"
XBE = repo_paths.orig("default.xbe")


@contextlib.contextmanager
def open_program(path="/default.xbe"):
    """Open an analysed program from the project. Yields (FlatProgramAPI, Program).
    Changes made inside the block are saved on exit."""
    import pyghidra
    pyghidra.start()
    project = pyghidra.open_project(PROJECT_DIR, PROJECT_NAME)
    try:
        with pyghidra.program_context(project, path) as program:
            from ghidra.program.flatapi import FlatProgramAPI
            from ghidra.util.task import TaskMonitor
            yield FlatProgramAPI(program), program
            if program.isChanged():
                program.getDomainFile().save(TaskMonitor.DUMMY)
    finally:
        project.close()


def import_and_analyze():
    """(Re)create the project with orig/default.xbe imported by the XBE loader and fully analysed."""
    import subprocess
    os.makedirs(PROJECT_DIR, exist_ok=True)
    tool = os.path.join(os.environ["GHIDRA_INSTALL_DIR"], "support", "analyzeHeadless.bat")
    return subprocess.call([tool, PROJECT_DIR, PROJECT_NAME, "-import", XBE, "-overwrite",
                            "-analysisTimeoutPerFile", "7200"])


def addr(program, va):
    return program.getAddressFactory().getDefaultAddressSpace().getAddress(va)


if __name__ == "__main__":
    if sys.argv[1:] == ["import"]:
        sys.exit(import_and_analyze())
    else:
        sys.exit(__doc__)
