"""Makes a game for iPhone and iPad, on a Mac with Xcode: tools/package.py FOLDER --iphone uses it.

It leaves an .ipa without a signature. Apple only lets it be installed once it is signed with an account of theirs, which each one has to have:
that is done with Xcode, or with any program for it. With `simulator`, it leaves an .app for the simulator of Xcode.
"""
import os
import pathlib
import plistlib
import re
import shutil
import subprocess
import sys

import android  # what makes a small icon bigger is there

LEAST = "15.0"


class Wrong(Exception):
    pass


def run(what, *args):
    done = subprocess.run([str(a) for a in args], capture_output=True, text=True, encoding="utf-8", errors="replace", stdin=subprocess.DEVNULL)
    if done.returncode:
        raise Wrong(f"{what} has gone wrong\n{(done.stdout + done.stderr)[-3000:]}")
    return done.stdout


def make(source, target, assets, work, to, name, game_id, version, tall, icon, notices, simulator=False, more=()):
    """All of it. The package is left in `to`: an .ipa, or a folder .app for the simulator."""
    if sys.platform != "darwin":
        raise Wrong("games for iPhone can only be made on a Mac, with Xcode: --github uses one of GitHub")
    kit = "iphonesimulator" if simulator else "iphoneos"
    run("getting ready for iPhone", "cmake", "-S", source, "-B", work, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_SYSTEM_NAME=iOS", f"-DCMAKE_OSX_SYSROOT={kit}", "-DCMAKE_OSX_ARCHITECTURES=arm64", f"-DCMAKE_OSX_DEPLOYMENT_TARGET={LEAST}", f"-DPython3_EXECUTABLE={sys.executable}", *more)
    run("building for iPhone", "cmake", "--build", work, "--target", target)
    found = [p for p in work.glob(f"**/{target}/{target}*") if p.name in (target, f"{target}.app")]
    program = next((p / target if p.suffix == ".app" else p for p in found), None)
    if not program or not program.is_file():
        raise Wrong("the game is not where it should be")
    short = re.sub(r"[^\w.-]+", "-", name).strip("-.") or "game"
    app = work / "Payload" / f"{short}.app"
    shutil.rmtree(app.parent, ignore_errors=True)
    app.mkdir(parents=True)
    shutil.copy2(program, app / short)
    shutil.copytree(assets, app / "assets")
    (app / "LICENCES.txt").write_text(notices, encoding="utf-8")
    (app / "icon.png").write_bytes(android.bigger_icon(icon))
    lying = ["UIInterfaceOrientationLandscapeLeft", "UIInterfaceOrientationLandscapeRight"]
    ways = lying + (["UIInterfaceOrientationPortrait"] if tall else [])
    keys = {"CFBundleName": name, "CFBundleDisplayName": name, "CFBundleExecutable": short, "CFBundleIdentifier": re.sub(r"[^A-Za-z0-9.-]", "-", game_id), "CFBundleVersion": version, "CFBundleShortVersionString": version, "CFBundlePackageType": "APPL", "MinimumOSVersion": LEAST, "LSRequiresIPhoneOS": True, "UIDeviceFamily": [1, 2], "UILaunchScreen": {}, "UIRequiresFullScreen": True, "UIStatusBarHidden": True, "UIApplicationSupportsIndirectInputEvents": True, "UISupportedInterfaceOrientations": ways, "UISupportedInterfaceOrientations~ipad": ways, "UIRequiredDeviceCapabilities": ["arm64", "metal"], "CFBundleIconFiles": ["icon.png"], "CFBundleSupportedPlatforms": ["iPhoneSimulator" if simulator else "iPhoneOS"]}
    with (app / "Info.plist").open("wb") as f:
        plistlib.dump(keys, f)
    to.parent.mkdir(parents=True, exist_ok=True)
    if simulator:
        run("signing it", "codesign", "--force", "-s", "-", app)
        shutil.rmtree(to, ignore_errors=True)
        shutil.copytree(app, to)
    else:
        to.unlink(missing_ok=True)
        run("packing it", "ditto", "-c", "-k", "--keepParent", app.parent, to)
    return keys["CFBundleIdentifier"]
