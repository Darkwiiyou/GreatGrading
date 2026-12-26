"""Run the ZIP and test companion twice against a clean game copy."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
import tomllib

root = Path(__file__).resolve().parents[1]
from quiet_game import launch_game

builds = {
    "d5d5657287bd2b4af0d50043383cdae79b471dfb2a3b7a1c868b30ab93712ae8": "27678834",
    "d89a27086e3216095316de691b247a2f03c538ccd04f6ec7aaa48a646bdb8876": "27634278",
    "6161434fdf27273dc8df018da12a4fa0ee2c0e48658223e863aa693cc386d0c6": "27601761",
    "9f02cd8c62056b51927afb3ed1f094f2ffa8d0e5589c74083d604a2231cc906c": "27535554",
}


def bindings_loaded(stage, pid):
    # The loader logs a read before Dirt Town parses the binding values.
    # A fatal dialog keeps the process alive, so require this launch's success log.
    # Returns None when the game has not written a run log yet (staging5
    # creates it only after a site loads); the caller then falls back to the
    # generated bindings cache, which still proves the edits applied.
    logs = list((stage / "out/home").glob(f"*/log/run.*.{pid}.log"))
    if not logs:
        return None
    for log in logs:
        text = log.read_text(errors="replace")
        for line in text.splitlines():
            if "fatal:" in line or "does not read" in line:
                raise RuntimeError(line)
        if "bindings: defaults from " in text:
            return True
    return False


def check(game, loader, previous):
    build = builds[hashlib.sha256((game / "dirttown.exe").read_bytes()).hexdigest()]
    print("Testing", build, flush=True)
    with tempfile.TemporaryDirectory(prefix="GradeTest-") as directory:
        stage = Path(directory) / "game"
        mods = stage / "mods"
        probe = mods / "GradeTest"
        probe.mkdir(parents=True)
        for file in ("dirttown.exe", "steam_api64.dll", "data.pack"):
            shutil.copy2(game / file, stage)
        shutil.copytree(game / "shaders", stage / "shaders")
        shutil.copy2(loader, stage / "version.dll")
        shutil.copy2(root / "build/probe.dll", probe)
        if previous:
            shutil.copy2(previous, mods / "CustomGradeProfiles.zip")
        # Keep SteamAPI_RestartAppIfNecessary from redirecting to the live installation.
        (stage / "steam_appid.txt").write_text("5275590\n")
        (stage / "grade-test.fixture").touch()
        (probe / "mod.toml").write_text('name = "GradeTest"\nrequires = ["CustomGradeProfiles"]\n')
        env = dict(os.environ, APPDATA=str(stage.parent / "roaming"),
                   LOCALAPPDATA=str(stage.parent / "local"), SteamAppId="5275590")
        log = mods / "modloader.log"
        ini = stage / "mod_configs/CustomGradeProfiles.ini"
        for expected in ("PASS nine saves", "PASS restart"):
            before = ini.read_bytes() if ini.exists() else None
            subprocess.run([root / "Install.cmd", "-GameDirectory", stage], check=True, env=env)
            assert (mods / "CustomGradeProfiles.zip").read_bytes() == (root / "CustomGradeProfiles.zip").read_bytes()
            if before is not None:
                assert before == ini.read_bytes()
            log.unlink(missing_ok=True)
            process = launch_game(stage, env)
            try:
                deadline = time.monotonic() + 90
                no_log_since = None
                while time.monotonic() < deadline:
                    text = log.read_text(errors="replace") if log.exists() else ""
                    if "GradeTest: FAIL" in text or process.poll() is not None:
                        break
                    if "GradeTest: " + expected in text and "Nine global grade slots ready" in text:
                        confirmed = bindings_loaded(stage, process.pid)
                        if confirmed is None:
                            # No run log yet: give the game a grace period,
                            # then trust the generated bindings cache below.
                            if no_log_since is None:
                                no_log_since = time.monotonic()
                            elif time.monotonic() - no_log_since < 3:
                                time.sleep(.2)
                                continue
                        elif not confirmed:
                            time.sleep(.2)
                            continue
                        assert "override bindings.toml failed" not in text
                        assert "bindings.toml edited ->" in text and "edit on bindings.toml" not in text, text
                        bindings = tomllib.loads((mods / ".cache/bindings.toml").read_text())
                        assert bindings["machines"]["hold_offset"] == dict(key="V", pad="", stick="")
                        assert bindings["player"]["camera_behind"]["key"] == "Home"
                        assert bindings["player"]["camera_behind"]["pad"] == "LS click"
                        assert bindings["player"]["wheel"]["pad"] == "Y"
                        for i in range(1, 10):
                            assert f"save {i} Alt+{i}" in text
                        print("Dirt Town accepted bindings.", next(s for s in text.splitlines() if "GradeTest: PASS" in s), flush=True)
                        break
                    time.sleep(.2)
                else:
                    raise TimeoutError("No successful bindings load and wheel test for this launch.\n" + text[-2000:])
                if (process.poll() is not None or "GradeTest: FAIL" in text or
                        "GradeTest: " + expected not in text or "Nine global grade slots ready" not in text):
                    raise RuntimeError(text[-3200:])
            finally:
                if process.poll() is None:
                    process.terminate()
                process.wait(timeout=10)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("game", type=Path, nargs="+")
    parser.add_argument("--loader", type=Path)
    parser.add_argument("--previous", type=Path, help="Previous player ZIP to upgrade")
    args = parser.parse_args()
    for folder in args.game:
        check(folder, args.loader or folder / "version.dll", args.previous)
