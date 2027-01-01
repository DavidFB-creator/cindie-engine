"""Tests of tools/package.py: what goes in the file that is given to people, and what is not let out."""
import os
import pathlib
import shutil
import subprocess
import sys
import tarfile
import tempfile
import zipfile

ENGINE = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ENGINE / "tools"))
import mcp  # noqa: E402
import package  # noqa: E402

bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print("ok  " if ok else "FAIL", what)


def run(*args):
    done = subprocess.run([sys.executable, str(ENGINE / "tools/package.py"), *map(str, args)], capture_output=True, text=True, encoding="utf-8", errors="replace", env={**os.environ, "PYTHONIOENCODING": "utf-8"})
    return done.returncode, done.stdout + done.stderr


built = mcp.build_folder(ENGINE, False) / "examples/floe/floe"
with tempfile.TemporaryDirectory() as t:
    t = pathlib.Path(t)
    code, said = run(ENGINE, "--built", built, "--name", "Ice & Penguins", "--version", "1.2.0", "--to", t / "dist")
    made = list((t / "dist").iterdir()) if (t / "dist").exists() else []
    check(code == 0 and len(made) == 1 and made[0].name.startswith("Ice-Penguins-1.2.0-"), "a game goes in a single file, with its name and its version")
    if code:
        print(said)
    names = [n for n in (zipfile.ZipFile(made[0]).namelist() if made[0].suffix == ".zip" else tarfile.open(made[0]).getnames()) if not n.endswith("/")]
    end = ".exe" if os.name == "nt" else ""
    mac = "Ice-Penguins/Ice-Penguins.app/Contents/"
    program, rest = (mac + "MacOS/Ice-Penguins", mac + "Resources/") if sys.platform == "darwin" else (f"Ice-Penguins/Ice-Penguins{end}", "Ice-Penguins/")
    check({program, rest + "assets/data.pak", rest + "LICENCES.txt", rest + "assets/open/OFL.txt"} <= set(names), "with its program, its files and its notices")
    check(all(n.startswith("Ice-Penguins/") for n in names) and len(names) < 10, "and nothing else")
    if made[0].suffix == ".gz":
        with tarfile.open(made[0]) as tar:
            one = tar.getmember("Ice-Penguins/Ice-Penguins")
            check(one.mode & 0o111 and not one.uname, "it can be opened, and does not say who has made it")
    shutil.unpack_archive(made[0], t / "seen")
    notices = (t / "seen" / rest / "LICENCES.txt").read_text(encoding="utf-8")
    check(all(w in notices for w in ("Sam Lantinga", "Sean Barrett", "Behdad Esfahbod", "Project Nayuki", "C-Indie Engine authors")), "the notices are those of what goes inside")
    check("opens in a clean folder" in said, "it is opened before giving it")

    code, said = run(ENGINE, "--built", mcp.build_folder(ENGINE, False) / "examples/moving/moving", "--to", t / "dist4")
    shutil.unpack_archive(next((t / "dist4").iterdir()), t / "seen4")
    check(code == 0 and "Erin Catto" in next((t / "seen4").rglob("LICENCES.txt")).read_text(encoding="utf-8"), "one with physics says who has made them")

    other = t / "other"
    shutil.copytree(built, other)
    (other / "assets/open/note.txt").write_text(f"made in {pathlib.Path.home()}/games", encoding="utf-8")
    code, said = run(ENGINE, "--built", other, "--to", t / "dist2")
    check(code != 0 and "of this computer" in said or pathlib.Path.home().name in ("root", "runner", "user"), "something with the folder of whoever builds it does not go out")
    (other / "assets/open/note.txt").unlink()
    pak = bytearray((other / "assets/data.pak").read_bytes())
    pak[: len(pak) // 2] = bytes(len(pak) // 2)
    (other / "assets/data.pak").write_bytes(pak)
    code, said = run(ENGINE, "--built", other, "--to", t / "dist3")
    check(code != 0 and "does not open" in said, "nor something that does not open")
    check(run(t)[0] != 0 and "there is no game" in run(t)[1], "a folder without a game is not one")
if os.name == "nt":
    head = package.imported(built / "floe.exe")
    check("KERNEL32.dll" in head and all(package.OF_WINDOWS.match(n) for n in head) and not package.OF_WINDOWS.match("libgcc_s_seh-1.dll"), "it is known what a program needs")
sys.exit(bool(bad))
