"""Checks the repository: every plugin is complete and listed, every version in n2plugins.json is the commit it says it is, and
no binary or SDK file is committed. Run it from anywhere, in a clone with its history."""
import json
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parent.parent
errors = []


def git(*args):
    return subprocess.run(["git", *args], cwd=root, capture_output=True)


index = json.loads((root / "n2plugins.json").read_text(encoding="utf-8"))
if index.get("format") != 1:
    errors.append("n2plugins.json: format must be 1")
listed = index["plugins"]
folders = {p.name for p in (root / "plugins").iterdir() if p.is_dir()}
for name in sorted(folders ^ set(listed)):
    errors.append(f"{name}: in only one of plugins/ and n2plugins.json")

for name in sorted(folders):
    for file in ("CMakeLists.txt", "README.md", "n2plugin.json"):
        if not (root / "plugins" / name / file).is_file():
            errors.append(f"plugins/{name}: no {file}")

for name, entry in sorted(listed.items()):
    where = f"n2plugins.json: {name}"
    if entry.get("folder") != f"plugins/{name}":
        errors.append(f"{where}: folder must be plugins/{name}")
    if not entry.get("description"):
        errors.append(f"{where}: no description")
    versions = entry.get("versions", {})
    if entry.get("latest") not in versions:
        errors.append(f"{where}: latest is not one of its versions")
    for version, commit in versions.items():
        if not re.fullmatch(r"[0-9a-f]{40}", commit):
            errors.append(f"{where} {version}: not a full commit hash")
            continue
        # A commit that a squashed or rebased pull request left behind would be gone one day
        if git("merge-base", "--is-ancestor", commit, "HEAD").returncode != 0:
            errors.append(f"{where} {version}: {commit} is not in this branch's history")
            continue
        shown = git("show", f"{commit}:plugins/{name}/n2plugin.json")
        manifest = json.loads(shown.stdout) if shown.returncode == 0 else {}
        if (manifest.get("name"), manifest.get("version")) != (name, version):
            errors.append(f"{where} {version}: the n2plugin.json of that commit says {manifest.get('name')} {manifest.get('version')}")
        if version == entry.get("latest"):
            for key in ("licence", "platforms"):
                if not manifest.get(key) or manifest.get(key) != entry.get(key):
                    errors.append(f"{where}: {key} differs from its n2plugin.json")

files = git("ls-files", "-z", "--cached", "--others", "--exclude-standard")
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
