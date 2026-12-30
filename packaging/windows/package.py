"""Build a per-user installer from a deployed Qt runtime directory."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

source = Path(__file__).resolve().parent
payload = Path(sys.argv[1]).resolve()
output = Path(sys.argv[2]).resolve()
for required in ("DukanPro.exe", "Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll",
                 "Qt6Sql.dll", "Qt6Network.dll", "sqldrivers/qsqlite.dll", "platforms/qwindows.dll"):
    if not (payload / required).is_file():
        sys.exit("Missing " + required)
with tempfile.TemporaryDirectory() as temp:
    build = Path(temp)
    for name in ("setup.nsi", "DukanPro.ico"):
        shutil.copy(source / name, build)
    shutil.copytree(payload, build / "payload")
    with (build / "remove-files.nsh").open("w", encoding="utf-8") as script:
        for path in sorted(payload.rglob("*"), reverse=True):
            relative = str(path.relative_to(payload)).replace("/", "\\")
            if '"' in relative or "$" in relative or "\n" in relative:
                sys.exit("Invalid installer filename")
            command = "RMDir" if path.is_dir() else "Delete"
            print(f'{command} "$INSTDIR\\{relative}"', file=script)
    subprocess.run(["makensis", "-V2", "setup.nsi"], cwd=build, check=True)
    shutil.copyfile(build / "DukanPro-Setup.exe", output)
