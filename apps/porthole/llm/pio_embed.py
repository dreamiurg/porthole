# PlatformIO pre-script: writes llm/generated/kiwi.h (llm/embed.py) before the firmware compiles.
# ruff: noqa: F821
# mypy: disable-error-code="name-defined"
import subprocess

Import("env")
subprocess.run([env.subst("$PYTHONEXE"), "llm/embed.py"], cwd=env.subst("$PROJECT_DIR"), check=True)
