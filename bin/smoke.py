"""Launch the staged app without inheriting the build's Qt search paths."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

app = Path(sys.argv[1]).resolve()
notices = {
    "win32": app.parent / "Licenses",
    "darwin": app.parent.parent / "Resources" / "Licenses",
}.get(sys.platform, app.parent.parent / "share" / "doc" / "threader")
for name in ("README.md", "LICENSE", "Geist.txt", "Lucide.txt", "LGPL-3.0-only.txt",
             "GPL-3.0-only.txt", "Qt-third-party.txt"):
    if not (notices / name).stat().st_size:
        raise SystemExit(f"Empty notice: {name}")

env = os.environ.copy()
for key in ("QT_PLUGIN_PATH", "QML2_IMPORT_PATH", "QML_IMPORT_PATH", "LD_LIBRARY_PATH",
            "DYLD_LIBRARY_PATH", "DYLD_FRAMEWORK_PATH"):
    env.pop(key, None)
if os.name == "nt":
    env["PATH"] = str(Path(os.environ["SystemRoot"]) / "System32")
with tempfile.TemporaryDirectory() as tmp:
    shot = Path(tmp) / "window.png"
    # Use the native platform plugin shipped by macdeployqt or windeployqt.
    env["QT_QPA_PLATFORM"] = {"win32": "windows", "darwin": "cocoa"}.get(sys.platform, "offscreen")
    env.update(QT_QUICK_BACKEND="software",
               OMARCHY_LOOK_SCREENSHOT=str(shot), THREADER_SCREENSHOTS=tmp)
    subprocess.run([app], env=env, cwd=tmp, timeout=30, check=True)
    if not shot.read_bytes().startswith(b"\x89PNG\r\n\x1a\n"):
        raise SystemExit("The packaged app did not render a PNG")
