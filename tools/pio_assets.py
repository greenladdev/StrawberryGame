# PlatformIO pre-build hook: regenerates src/assets/* from assets_src/ when
# any source is newer than the generated files.
import os
import subprocess
import sys

Import("env")  # noqa: F821  (provided by PlatformIO)

ROOT = env["PROJECT_DIR"]  # noqa: F821
PY = env.subst("$PYTHONEXE")  # noqa: F821

# (generator script, outputs, source dirs/files)
STEPS = [
    ("tools/png2c.py", ["src/assets/assets.h", "src/assets/assets.cpp"],
     ["assets_src/assets.json", "assets_src/palettes.json", "assets_src/sprites",
      "assets_src/tiles", "tools/png2c.py"]),
]
if os.path.exists(os.path.join(ROOT, "tools/chunk2c.py")):
    STEPS.append(("tools/chunk2c.py",
                  ["src/assets/chunks.h", "src/assets/chunks.cpp"],
                  ["assets_src/chunks", "tools/chunk2c.py", "tools/fairness.py",
                   "src/game/physics_constants.h"]))


def newest(paths):
    t = 0
    for p in paths:
        p = os.path.join(ROOT, p)
        if os.path.isdir(p):
            for d, _, files in os.walk(p):
                for f in files:
                    if f.endswith(".md"):
                        continue   # documentation doesn't affect generated data
                    t = max(t, os.path.getmtime(os.path.join(d, f)))
        elif os.path.exists(p):
            t = max(t, os.path.getmtime(p))
    return t


def oldest(paths):
    ts = [os.path.getmtime(os.path.join(ROOT, p)) for p in paths
          if os.path.exists(os.path.join(ROOT, p))]
    return min(ts) if len(ts) == len(paths) else 0


for script, outs, srcs in STEPS:
    if newest(srcs) > oldest(outs):
        print(f"assets: running {script}")
        r = subprocess.run([PY, os.path.join(ROOT, script)], cwd=ROOT)
        if r.returncode != 0:
            sys.stderr.write(f"assets: {script} failed\n")
            env.Exit(1)  # noqa: F821
        # Generators skip rewriting unchanged files; mark them fresh anyway.
        for o in outs:
            os.utime(os.path.join(ROOT, o), None)
