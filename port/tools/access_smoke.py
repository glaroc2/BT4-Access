#!/usr/bin/env python3
"""The accessible Windows package before it is published, on a clean machine without the game's data: opened, the
game must start its setup, and the setup must speak. What needs a disc image is not covered.
    python -I port/tools/access_smoke.py <zip> <empty folder>"""
import os, pathlib, subprocess, sys, time, zipfile

archive, folder = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
folder.mkdir(parents=True)
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None, "damaged archive"
    names = set(z.namelist())
    z.extractall(folder)
need = ["BT4decomp.exe", "BT4decomp.dat", "BT4decomp-setup.exe", "SDL3.dll", "prism.dll", "a11y_es.txt", "README-accessibility.txt",
        "LEEME.txt", "licenses/prism/NOTICE.txt", "licenses/prism/SOURCE.txt"]
missing = [n for n in need if "BT4decomp/" + n not in names]
assert not missing, f"missing: {missing}"
assert not [n for n in names if n.lower().endswith(".iso") or "/gamedata/" in n.lower()], "game data in the package"
# This machine is run as administrator, where tmpfile works: its name must not be there at all (gs/asset_bank.c says why).
assert b"tmpfile" not in (folder / "BT4decomp/BT4decomp.exe").read_bytes(), "the game uses tmpfile: no voices without administrator rights"
log = folder / "speech.txt"
env = {k: v for k, v in os.environ.items() if not k.startswith(("BT3_", "BT4_"))}
env.update(BT4_RENDER_TEST="1", BT4_SETUP_UI_LANGUAGE="en", BT3_A11Y_LOG=str(log), BT3_SETUP_QUIT="200", SDL_AUDIO_DRIVER="dummy")
out = folder / "game.txt"  # (a file, not a pipe: the setup inherits it and stays open)
with open(out, "wb") as f:
    code = subprocess.run([str(folder / "BT4decomp/BT4decomp.exe")], cwd=folder / "BT4decomp", env=env, timeout=90,
                          stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT).returncode
print(out.read_text(encoding="utf-8", errors="replace"), flush=True)
said = ""
for _ in range(40):
    said = log.read_text(encoding="utf-8", errors="replace") if log.is_file() else ""
    if "Installation" in said and "selected" in said:
        break
    time.sleep(1)
print(said)
subprocess.run(["taskkill", "/F", "/IM", "BT4decomp-setup.exe"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) if os.environ.get("CI") else None
assert code == 0, f"the game ended with {code}"
assert "Installation" in said and "selected" in said, "the setup did not speak"
print("the game opened its setup, and the setup spoke")
