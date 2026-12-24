"""Checks the repository: every plugin is complete and listed, and no binary or SDK file is committed. Run it from the root."""
import json
import pathlib
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parent.parent
errors = []
index = json.loads((root / "plugins.json").read_text(encoding="utf-8"))
listed = {}
for entry in index["plugins"]:
    for key in ("name", "version", "description", "path", "license", "pluginAbi", "platforms"):
        if key not in entry:
            errors.append(f"plugins.json: {entry.get('name', '?')} has no {key}")
    listed[entry["name"]] = entry
    if entry["path"] != f"plugins/{entry['name']}":
        errors.append(f"plugins.json: {entry['name']} must be in plugins/{entry['name']}")

folders = {p.name for p in (root / "plugins").iterdir() if p.is_dir()}
for name in sorted(folders ^ set(listed)):
    errors.append(f"{name}: in only one of plugins/ and plugins.json")
for name in sorted(folders):
    for file in ("CMakeLists.txt", "README.md"):
        if not (root / "plugins" / name / file).is_file():
            errors.append(f"plugins/{name}: no {file}")

files = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=root, capture_output=True, check=True)
for name in filter(None, files.stdout.decode("utf-8").split("\0")):
    path = root / name
    if path.is_file() and b"\0" in path.read_bytes():
        errors.append(f"{name}: a binary file")
    if path.name.lower().startswith(("steam_api", "libsteam_api", "isteam")):
        errors.append(f"{name}: a file of the Steamworks SDK")

for error in errors:
    print(f"error: {error}")
print(f"{len(folders)} plugin(s), {len(errors)} error(s)")
sys.exit(1 if errors else 0)
