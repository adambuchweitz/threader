"""Launch the staged app without inheriting the build's Qt search paths."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

app = Path(sys.argv[1]).resolve()
env = os.environ.copy()
for key in ("QT_PLUGIN_PATH", "QML2_IMPORT_PATH", "QML_IMPORT_PATH", "LD_LIBRARY_PATH",
            "DYLD_LIBRARY_PATH", "DYLD_FRAMEWORK_PATH"):
    env.pop(key, None)
if os.name == "nt":
    env["PATH"] = str(Path(env["SystemRoot"]) / "System32")
with tempfile.TemporaryDirectory() as tmp:
    shot = Path(tmp) / "window.png"
    env.update(QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
               OMARCHY_LOOK_SCREENSHOT=str(shot), THREADER_SCREENSHOTS=tmp)
    subprocess.run([app], env=env, cwd=tmp, timeout=30, check=True)
    if not shot.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"):
        raise SystemExit("The packaged app did not render a PNG")
