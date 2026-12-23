from pathlib import Path
import tomllib
import zipfile

root = Path(__file__).resolve().parent
manifest = root / "mod.toml"
data = tomllib.loads(manifest.read_text())
settings = {item["name"]: item["default"] for item in data["setting"]}
for i in range(1, 10):
    assert settings[f"save {i}"] == f"Alt+{i}"
    assert settings[f"slot {i}"] == "stock"
output = root / "CustomGradeProfiles.zip"
with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED) as archive:
    for path in (manifest, root / "build/CustomGradeProfiles.dll", root / "README.md"):
        archive.write(path, "mods/CustomGradeProfiles/" + path.name)
print(output)

installer = root / "GreatGrading-Installer.zip"
with zipfile.ZipFile(installer, "w", compression=zipfile.ZIP_DEFLATED) as archive:
    for name in ("Install.cmd", "Install.ps1", "README.md", output.name):
        archive.write(root / name, name)
print(installer)
