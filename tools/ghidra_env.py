"""Shared PyGhidra setup for project tools.

Paths can be overridden with GHIDRA_INSTALL_DIR and JAVA_HOME. The Ghidra
project lives in build/ghidra/b3.gpr; create and analyse it with:

    python tools/ghidra_env.py import     # import orig/default.xbe (XBE loader) and auto-analyse

Use from other tools:

    from ghidra_env import open_program
    with open_program() as (flat, program):
        fm = program.getFunctionManager()
"""
import contextlib
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
os.environ.setdefault("GHIDRA_INSTALL_DIR", r"C:\Tools\ghidra\ghidra_12.0.3_PUBLIC")
os.environ.setdefault("JAVA_HOME", r"C:\Program Files\Eclipse Adoptium\jdk-21.0.12.101-hotspot")
PROJECT_DIR = os.path.join(ROOT, "build", "ghidra")
PROJECT_NAME = "b3"
XBE = os.path.join(ROOT, "orig", "default.xbe")


@contextlib.contextmanager
def open_program(analyze=False):
    """Open default.xbe from the project (importing it if needed). Yields (FlatProgramAPI, Program)."""
    import pyghidra
    pyghidra.start()
    os.makedirs(PROJECT_DIR, exist_ok=True)
    with pyghidra.open_program(XBE, project_location=PROJECT_DIR, project_name=PROJECT_NAME,
                               analyze=analyze) as flat:
        yield flat, flat.getCurrentProgram()


def addr(program, va):
    return program.getAddressFactory().getDefaultAddressSpace().getAddress(va)


if __name__ == "__main__":
    if sys.argv[1:] == ["import"]:
        with open_program(analyze=True) as (flat, program):
            print(program.getName(), program.getFunctionManager().getFunctionCount(), "functions")
    else:
        sys.exit(__doc__)
