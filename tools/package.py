"""Leaves a game ready to be given to anybody: python tools/package.py FOLDER

It builds it, puts in a file only what is needed to play, with the notices that its licences ask for, and then opens it in a clean folder, as
whoever downloads it will, to see that it works. It is left in FOLDER/dist: a .zip on Windows and on a Mac, and a .tar.gz on Linux, because each
one is built on its own system.

  --github        does not build anything: writes .github/workflows/release.yml, with which GitHub builds all of them each time that a version is
                  tagged, and leaves them in its page of releases
  --android       for phones and tablets with Android: an .apk, made here with the tools of Android Studio. With --phone, it also installs it and
                  opens it in the one that is plugged in. It goes signed with a key that is only for trying: --key says another one, with its
                  password in ANDROID_KEY_PASSWORD
  --iphone        for iPhone and iPad, only on a Mac: an .ipa that has to be signed with an account of Apple to be installed
  --built FOLDER  with one that is already built, such as build/examples/caves/caves; then --name and --version say what it is called
"""
import argparse
import os
import pathlib
import plistlib
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import zipfile

ENGINE = pathlib.Path(__file__).resolve().parent.parent
WINDOWS, MAC = os.name == "nt", sys.platform == "darwin"
END = ".exe" if WINDOWS else ""
# what every Windows has since the 10; anything else would be missing in the computer of whoever plays
OF_WINDOWS = re.compile(r"(?i)^(api-ms-win-.*|advapi32|gdi32|imm32|kernel32|ole32|oleaut32|setupapi|shell32|user32|version|winmm|ws2_32|iphlpapi|ntdll|dwmapi|bcrypt|ucrtbase|rpcrt4|cfgmgr32|dbghelp|shlwapi|uxtheme|hid|crypt32)\.dll$")
OF_LINUX = ("libc.so", "libm.so", "libdl.so", "libpthread.so", "librt.so", "ld-linux", "linux-vdso", "libgcc_s.so")
OLD_GLIBC = (2, 35)  # that of Ubuntu 22.04: a program built with a newer one does not open there


def stop(why):
    sys.exit(f"It has not been packaged: {why}")


def what_it_is(folder):
    """How it is called and which version it is: from its CMakeLists.txt and its code."""
    text = (folder / "CMakeLists.txt").read_text(encoding="utf-8") if (folder / "CMakeLists.txt").exists() else ""
    project = re.search(r"project\(\s*(\S+)(?:[^)]*?VERSION\s+([\d.]+))?", text)
    if not project or "engine_game(" not in text:
        stop(f"in {folder} there is no game: it needs a CMakeLists.txt with engine_game()")
    code = "".join(p.read_text(encoding="utf-8", errors="replace") for p in [*folder.glob("*.c"), *folder.glob("src/**/*.c")])
    name = re.search(r'\.name\s*=\s*"([^"]+)"[^}]*?\.id\s*=\s*"([^"]+)"', code, re.S)
    if name and name[2].startswith("dev.example."):
        print(f'note: .id is still "{name[2]}". Change it before the first version: on Linux the saved games go in a folder with that name')
    return (name[1] if name else project[1]), project[2] or "0.1.0", project[1]


def build(folder):
    """Builds it as it is given, in a folder apart. Where its program is."""
    out = folder / "build" / "package"
    paths = [str(p) for p in (pathlib.Path("C:/msys64/ucrt64/bin"),) if WINDOWS and p.is_dir()]
    env = {**os.environ, "PATH": os.pathsep.join([*paths, os.environ["PATH"]])}
    for order in (["cmake", "-S", str(folder), "-B", str(out), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", *(["-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"] if MAC else []), *([f"-DENGINE={os.environ['ENGINE']}"] if os.environ.get("ENGINE") else [])], ["cmake", "--build", str(out)]):
        done = subprocess.run(order, env=env, capture_output=True, text=True, encoding="utf-8", errors="replace")
        if done.returncode:
            stop("it does not build\n" + (done.stdout + done.stderr)[-3000:])
    found = [p for p in out.glob(f"**/*{END}") if p.is_file() and (p.parent / "assets/data.pak").exists() and os.access(p, os.X_OK) and p.suffix == END]
    if len(found) != 1:
        stop(f"there have to be one program, and there are {len(found)}")
    return found[0]


def section(path, start, end=None):
    """A piece of a file, from a text to another one."""
    text = path.read_text(encoding="utf-8")
    text = text[text.index(start) :]
    return (text[: text.index(end)] if end else text).strip()


def licences(program):
    """The notices of what goes inside: they are all short, and all ask to go with it."""
    data = program.read_bytes()
    parts = [
        ("C-Indie Engine", (ENGINE / "LICENSE").read_text(encoding="utf-8")),
        ("SDL", (ENGINE / "third_party/SDL/LICENSE.txt").read_text(encoding="utf-8")),
        ("HarfBuzz", section(ENGINE / "third_party/harfbuzz/COPYING", "HarfBuzz is licensed")),
        ("stb", section(ENGINE / "third_party/stb/LICENSE", "ALTERNATIVE A", "-----")),
    ]
    if b"/talk" in data and b"Sec-WebSocket" in data:  # the module of the phones
        parts.append(("QR Code generator", re.sub(r"(?m)^ \* ?", "", section(ENGINE / "third_party/qrcodegen/qrcodegen.h", " * Copyright", " */"))))
    if b"a thing has no good shape" in data:  # the module of the physics
        parts.append(("Box2D", (ENGINE / "third_party/box2d/LICENSE").read_text(encoding="utf-8")))
    return "What this game is made with, and what each one asks to be told.\nWhat is its own, such as its music or its letters, is in assets/open, if it has any.\n" + "".join(
        f"\n\n{'=' * 80}\n{name}\n{'=' * 80}\n\n{text.strip()}\n" for name, text in parts
    )


def imported(program):
    """The libraries that a program of Windows asks for, read from the program itself, so that no other tool is needed."""
    data = program.read_bytes()
    head = struct.unpack_from("<I", data, 0x3C)[0]
    count, optional = struct.unpack_from("<H", data, head + 6)[0], struct.unpack_from("<H", data, head + 20)[0]
    table = struct.unpack_from("<I", data, head + 24 + 120)[0]
    pieces = [struct.unpack_from("<IIII", data, head + 24 + optional + 40 * i + 8) for i in range(count)]
    where = lambda at: next(at - start + raw for size, start, _, raw in pieces if start <= at < start + max(size, 1))
    names, at = [], where(table)
    while name := struct.unpack_from("<I", data, at + 12)[0]:
        begin = where(name)
        names.append(data[begin : data.index(b"\0", begin)].decode("ascii"))
        at += 20
    return names


def check_program(program):
    """What would make it not open in another computer."""
    if WINDOWS:
        strange = [n for n in imported(program) if not OF_WINDOWS.match(n)]
        if strange:
            stop(f"it needs {', '.join(strange)}, which are only in this computer")
        return ["it only needs what Windows 10 has"]
    if MAC:
        needs = [l.split()[0] for l in subprocess.run(["otool", "-L", str(program)], capture_output=True, text=True).stdout.splitlines() if l.startswith("\t")]
        strange = [n for n in needs if not n.startswith(("/usr/lib/", "/System/Library/"))]
        if strange:
            stop(f"it needs {', '.join(strange)}, which are only in this computer")
        which = subprocess.run(["lipo", "-archs", str(program)], capture_output=True, text=True).stdout.split()
        return [f"it only needs what every Mac has, and it is for {' and '.join(which)}"]
    needs = subprocess.run(["ldd", str(program)], capture_output=True, text=True).stdout
    strange = [l.split()[0] for l in needs.splitlines() if l.split() and not any(pathlib.PurePath(l.split()[0]).name.startswith(o) for o in OF_LINUX)]
    if strange:
        stop(f"it needs {', '.join(strange)}, which may not be there")
    versions = {tuple(map(int, v.decode().split("."))) for v in re.findall(rb"GLIBC_(\d+\.\d+)", program.read_bytes())}
    newest = max(versions, default=(0, 0))
    said = f"it needs glibc {newest[0]}.{newest[1]}"
    if newest > OLD_GLIBC:
        said += ", which is that of this Linux: it does not open in older ones. For everybody, build it with --github, which uses an old one"
    return [said]


def check_private(folder):
    """Nothing of whoever builds it goes out with it."""
    home = pathlib.Path.home()
    secrets = {str(home), home.as_posix()} if len(home.parts) > 1 and home.name not in ("root", "runner", "user") else set()
    for path in folder.rglob("*"):
        if path.is_file():
            data = path.read_bytes().lower()
            for one in secrets:
                if one.lower().encode() in data:
                    stop(f"{path.name} has {one} inside, which is of this computer")
    return "nothing of this computer goes in it"


def mac_program(clean, program, short, name, version):
    """On a Mac a program is a folder with its name, and inside, each thing has its place."""
    inside = clean / f"{short}.app/Contents"
    (inside / "MacOS").mkdir(parents=True)
    shutil.copytree(program.parent / "assets", inside / "Resources/assets")
    shutil.copy2(program, inside / "MacOS" / short)
    who = re.sub(r"[^a-z0-9-]", "", short.lower()) or "game"
    keys = {"CFBundleName": name, "CFBundleDisplayName": name, "CFBundleExecutable": short, "CFBundleIdentifier": f"game.{who}", "CFBundleVersion": version, "CFBundleShortVersionString": version, "CFBundlePackageType": "APPL", "LSMinimumSystemVersion": "11.0", "NSHighResolutionCapable": True, "LSApplicationCategoryType": "public.app-category.games"}
    with (inside / "Info.plist").open("wb") as f:
        plistlib.dump(keys, f)
    (inside / "Resources/LICENCES.txt").write_text(licences(program), encoding="utf-8")
    # it is signed by nobody, but without this a Mac says that it is damaged, and not only that it does not know who made it
    done = subprocess.run(["codesign", "--force", "-s", "-", str(clean / f"{short}.app")], capture_output=True, text=True)
    if done.returncode:
        stop(f"it could not be signed: {done.stderr}")


def pack(folder, to):
    """All of it in a file, inside a folder with its name, so that it does not scatter."""
    to.parent.mkdir(parents=True, exist_ok=True)
    to.unlink(missing_ok=True)
    if MAC:  # the one of the system, which keeps what can be opened and what is signed
        subprocess.run(["ditto", "-c", "-k", "--keepParent", str(folder), str(to)], check=True)
        return
    files = sorted(p for p in folder.rglob("*") if p.is_file())
    if to.suffix == ".zip":
        with zipfile.ZipFile(to, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for p in files:
                z.write(p, p.relative_to(folder.parent).as_posix())
    else:
        with tarfile.open(to, "w:gz") as t:
            for p in files:
                info = t.gettarinfo(str(p), p.relative_to(folder.parent).as_posix())
                info.uid = info.gid = 0
                info.uname = info.gname = ""  # it is nobody's business who has made it
                with p.open("rb") as f:
                    t.addfile(info, f)


def try_it(package, program):
    """As whoever downloads it: in a folder with any name, and from another one."""
    with tempfile.TemporaryDirectory() as t:
        there = pathlib.Path(t) / "Descargas de José (1)"
        there.mkdir()
        if MAC:
            subprocess.run(["ditto", "-x", "-k", str(package), str(there)], check=True)
        else:
            shutil.unpack_archive(package, there, **({"filter": "data"} if package.suffix == ".gz" and sys.version_info >= (3, 12) else {}))
        inside = next(there.iterdir())
        seen = there / "seen.rgba"
        done = subprocess.run([str(inside / program), "--shot", str(seen), "--at", "2"], cwd=t, capture_output=True, text=True, errors="replace", timeout=120)
        if done.returncode or not seen.exists():
            stop(f"it does not open in a clean folder (code {done.returncode})\n{(done.stdout + done.stderr)[-1500:]}")
        data = seen.read_bytes()[8:]
        if len(set(data[i : i + 4] for i in range(0, len(data), 4 * 997))) < 2:
            stop("it opens in a clean folder, but nothing is seen after two seconds: all of it has the same colour")
        left = sorted(p.name for p in inside.iterdir())
    return f"it opens in a clean folder, and something is seen ({', '.join(left)})"


def github(folder, project):
    """The instructions for GitHub to build it on the three systems."""
    remote = subprocess.run(["git", "-C", str(ENGINE), "remote", "get-url", "origin"], capture_output=True, text=True).stdout.strip()
    where = re.search(r"github\.com[:/]([\w.-]+/[\w.-]+?)(?:\.git)?$", remote)
    which = subprocess.run(["git", "-C", str(ENGINE), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    known = subprocess.run(["git", "-C", str(ENGINE), "branch", "-r", "--contains", which], capture_output=True, text=True).stdout.strip()
    if not where or not known:
        stop("GitHub has to get the engine from somewhere, and this copy of it has something that has not been uploaded")
    text = (ENGINE / "tools/release.yml").read_text(encoding="utf-8").replace("@ENGINE@", where[1]).replace("@WHICH@", which)
    to = folder / ".github/workflows/release.yml"
    to.parent.mkdir(parents=True, exist_ok=True)
    to.write_text(text, encoding="utf-8", newline="\n")
    print(f"It is in {to}. Upload it, and from then on: git tag v0.1.0, and git push --tags. In some minutes, {project} for Windows, Linux and Mac is in the page of releases, as a draft: look at it before publishing it.")


def short_of(name):
    """A name for files."""
    return re.sub(r"[^\w.-]+", "-", name).strip("-.") or "game"


def for_phone(folder, program, name, version, short, project, asked, iphone):
    """The same game, in a package for Android or for iPhone."""
    sys.path.insert(0, str(ENGINE / "tools"))
    import android
    import ios

    code = "".join(p.read_text(encoding="utf-8", errors="replace") for p in [*folder.glob("*.c"), *folder.glob("src/**/*.c")])
    found = {k: re.search(rf'\.{k}\s*=\s*"([^"]+)"', code) for k in ("id", "icon")}
    listed = (folder / "CMakeLists.txt").read_text(encoding="utf-8")
    assets = re.search(r"ASSETS\s+(\S+)", listed)
    icon = folder / assets[1] / found["icon"][1] if assets and found["icon"] else pathlib.Path()
    icon = icon if icon.is_file() else ENGINE / "examples/blank/assets/art/icon.png"
    target = re.search(r"engine_game\(\s*(\S+)", listed)[1]
    game_id, tall = found["id"][1] if found["id"] else f"dev.example.{project}", bool(re.search(r"\.tall\s*=\s*true", code))
    more = [f"-DENGINE={pathlib.Path(os.environ['ENGINE']).as_posix()}"] if os.environ.get("ENGINE") else []
    place = (asked.to or folder / "dist").resolve()
    try:
        if iphone:
            to = place / f"{short}-{version}-{'simulator.app' if asked.simulator else 'iphone.ipa'}"
            ios.make(folder, target, program.parent / "assets", folder / "build" / ("simulator" if asked.simulator else "iphone"), to, name, game_id, version, tall, icon, licences(program), asked.simulator, more)
            print(f"{to}\nok   it is for iOS {ios.LEAST} or later" + ("" if asked.simulator else ". It has to be signed with an account of Apple before it can be installed"))
            return
        to = place / f"{short}-{version}-android.apk"
        key = (asked.key.resolve(), os.environ.get("ANDROID_KEY_PASSWORD", "")) if asked.key else None
        who = android.make(folder, target, program.parent / "assets", folder / "build/android", to, name, game_id, version, tall, icon, licences(program), ["arm64-v8a", "x86_64"], more, key)
        print(f"{to}\n{to.stat().st_size / 1e6:.1f} MB\nok   it is for Android {android.OLDEST} or later, with its key in place" + ("" if key else ", which is only for trying"))
        if asked.phone:
            print("ok   " + android.open_in_phone(to, who))
    except (android.Wrong, ios.Wrong) as e:
        stop(str(e))


def main():
    sys.stdout.reconfigure(encoding="utf-8")  # a folder can have any letters
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("folder", type=pathlib.Path)
    ask.add_argument("--github", action="store_true")
    ask.add_argument("--android", action="store_true")
    ask.add_argument("--phone", action="store_true")
    ask.add_argument("--key", type=pathlib.Path)
    ask.add_argument("--iphone", action="store_true")
    ask.add_argument("--simulator", action="store_true", help=argparse.SUPPRESS)
    ask.add_argument("--built", type=pathlib.Path)
    ask.add_argument("--name")
    ask.add_argument("--version")
    ask.add_argument("--to", type=pathlib.Path)
    asked = ask.parse_args()
    folder = asked.folder.resolve()
    if asked.built:
        name, version = asked.name or asked.built.resolve().name, asked.version or "0.1.0"
        program = next((p for p in asked.built.resolve().iterdir() if p.is_file() and p.suffix == END and os.access(p, os.X_OK)), None)
        if not program or not (program.parent / "assets/data.pak").exists():
            stop(f"in {asked.built} there is no game that is built")
    else:
        name, version, project = what_it_is(folder)
        if asked.github:
            github(folder, name)
            return
        print(f"building {name} {version}: the first time it takes some minutes", flush=True)
        program = build(folder)
        if asked.iphone or asked.simulator:
            for_phone(folder, program, name, version, short_of(name), project, asked, True)
            return
        if asked.android or asked.phone:
            for_phone(folder, program, name, version, short_of(name), project, asked, False)
            return
    short = short_of(name)
    package = (asked.to or folder / "dist").resolve() / f"{short}-{version}-{'windows.zip' if WINDOWS else 'mac.zip' if MAC else 'linux.tar.gz'}"
    good = check_program(program)
    with tempfile.TemporaryDirectory() as t:
        clean = pathlib.Path(t) / short
        inside = short + END
        if MAC:
            mac_program(clean, program, short, name, version)
            inside = f"{short}.app/Contents/MacOS/{short}"
        else:
            shutil.copytree(program.parent / "assets", clean / "assets")
            shutil.copy2(program, clean / inside)
            (clean / "LICENCES.txt").write_text(licences(program), encoding="utf-8", newline="\r\n" if WINDOWS else "\n")
        good.append(check_private(clean))
        pack(clean, package)
    good.append(try_it(package, inside))
    print(f"{package}\n{package.stat().st_size / 1e6:.1f} MB\n" + "\n".join(f"ok   {g}" for g in good))


if __name__ == "__main__":
    main()
