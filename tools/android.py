"""Makes the package of a game for Android, with only the tools of its SDK, and without Gradle: tools/package.py FOLDER --android uses it.

It needs the SDK of Android, with its build-tools, a platform and the NDK, and a JDK; Android Studio brings all of it. The game has to be built
already for this computer, because its files are the same.
"""
import os
import pathlib
import re
import shutil
import struct
import subprocess
import sys
import time
import zipfile
import zlib
from xml.sax.saxutils import escape

ENGINE = pathlib.Path(__file__).resolve().parent.parent
SDL = ENGINE / "third_party/SDL/android-project/app/src/main/java/org/libsdl/app"
LEAST, OLDEST = 26, "8"  # before it, Vulkan is hardly ever good
END = ".exe" if os.name == "nt" else ""
ICON = 192


class Wrong(Exception):
    pass


def newest(folder, what):
    """The latest version of something that has one folder for each."""
    found = sorted((p for p in folder.glob("*") if p.is_dir()), key=lambda p: [int(n) for n in re.findall(r"\d+", p.name)])
    if not found:
        raise Wrong(f"the SDK of Android has no {what}: install it with Android Studio, in its SDK Manager")
    return found[-1]


def tools():
    """Where each thing is."""
    places = [os.environ.get("ANDROID_HOME"), os.environ.get("ANDROID_SDK_ROOT"), os.environ.get("LOCALAPPDATA", "") + "/Android/Sdk", pathlib.Path.home() / "Android/Sdk", pathlib.Path.home() / "Library/Android/sdk"]
    sdk = next((pathlib.Path(p) for p in places if p and (pathlib.Path(p) / "platforms").is_dir()), None)
    if not sdk:
        raise Wrong("there is no SDK of Android here: install Android Studio, or say where it is with ANDROID_HOME")
    java = os.environ.get("JAVA_HOME")
    javac = pathlib.Path(java) / f"bin/javac{END}" if java and (pathlib.Path(java) / f"bin/javac{END}").exists() else shutil.which("javac")
    if not javac:
        raise Wrong("there is no JDK here: Android Studio brings one, and JAVA_HOME says where it is")
    return {"sdk": sdk, "build": newest(sdk / "build-tools", "build-tools"), "platform": newest(sdk / "platforms", "platform"), "ndk": newest(sdk / "ndk", "NDK"), "java": pathlib.Path(javac).resolve().parent}


def run(what, *args, cwd=None, env=None):
    done = subprocess.run([str(a) for a in args], cwd=cwd, env=env, capture_output=True, text=True, encoding="utf-8", errors="replace", stdin=subprocess.DEVNULL)
    if done.returncode:
        raise Wrong(f"{what} has gone wrong\n{(done.stdout + done.stderr)[-3000:]}")
    return done.stdout


def java_tool(have, name, *args):
    """d8 and apksigner are programs in Java with a script around them, which on Windows does not like spaces."""
    jar = next((have["build"] / "lib").glob(f"{name}.jar"))
    main = ["-cp", jar, "com.android.tools.r8.D8"] if name == "d8" else ["-jar", jar]
    return run(name, have["java"] / f"java{END}", *main, *args)


def compile_game(have, source, out, abi, target, more):
    """The game and the engine, for one kind of processor."""
    env = {**os.environ}
    if os.name == "nt" and pathlib.Path("C:/msys64/ucrt64/bin").is_dir():
        env["PATH"] = "C:\\msys64\\ucrt64\\bin;" + env["PATH"]
    run("getting ready for Android", "cmake", "-S", source, "-B", out, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_TOOLCHAIN_FILE={(have['ndk'] / 'build/cmake/android.toolchain.cmake').as_posix()}",
        f"-DANDROID_ABI={abi}", f"-DANDROID_PLATFORM=android-{LEAST}", f"-DPython3_EXECUTABLE={pathlib.Path(sys.executable).as_posix()}", *more, env=env)  # fmt: skip
    run("building for Android", "cmake", "--build", out, "--target", target, env=env)
    found = list(out.glob(f"**/{target}/libmain.so"))
    if len(found) != 1:
        raise Wrong(f"there has to be one game, and there are {len(found)}")
    return found[0]


def bigger_icon(png):
    """A small icon, such as one in pixels, made bigger with its pixels in sight: Android would make it blurry. What is not understood stays as it is."""
    data = png.read_bytes()
    width, height, depth, kind, _, _, laced = struct.unpack(">IIBBBBB", data[16:29])
    parts, at = b"", 8
    while at < len(data):
        size = struct.unpack(">I", data[at : at + 4])[0]
        parts += data[at + 8 : at + 8 + size] if data[at + 4 : at + 8] == b"IDAT" else b""
        at += size + 12
    if (depth, laced) != (8, 0) or kind not in (2, 6) or max(width, height) * 2 > ICON:
        return data
    each, raw, rows, before = 4 if kind == 6 else 3, zlib.decompress(parts), [], bytes(width * 4)
    before = bytes(width * each)
    for y in range(height):
        how, line = raw[y * (width * each + 1)], bytearray(raw[y * (width * each + 1) + 1 : (y + 1) * (width * each + 1)])
        for i in range(len(line)):
            a, b, c = (line[i - each] if i >= each else 0), before[i], (before[i - each] if i >= each else 0)
            p = a + b - c
            near = a if abs(p - a) <= abs(p - b) and abs(p - a) <= abs(p - c) else b if abs(p - b) <= abs(p - c) else c
            line[i] = (line[i] + (0, a, b, (a + b) // 2, near)[how]) & 255
        rows.append(bytes(line))
        before = rows[-1]
    times = ICON // max(width, height)
    big = b"".join((b"\0" + b"".join(row[i : i + each] * times for i in range(0, len(row), each))) * times for row in rows)
    part = lambda name, body: struct.pack(">I", len(body)) + name + body + struct.pack(">I", zlib.crc32(name + body))
    return data[:8] + part(b"IHDR", struct.pack(">IIBBBBB", width * times, height * times, 8, kind, 0, 0, 0)) + part(b"IDAT", zlib.compress(big, 9)) + part(b"IEND", b"")


MOST_CODE = 2100000000  # the biggest number of a version that the shop takes


def code_of(version, code=None):
    """The number by which Android knows which version is newer. Two different ones never have the same, and the later one has the bigger one."""
    if code is not None:
        if not 0 < code <= MOST_CODE:
            raise Wrong(f"the number of a version goes from 1 to {MOST_CODE}, and not {code}")
        return code
    numbers = re.fullmatch(r"(\d+)(?:\.(\d+))?(?:\.(\d+))?", version)
    first, second, third = (int(n or 0) for n in numbers.groups()) if numbers else (0, 0, 0)
    if not numbers or second > 99 or third > 99 or not 0 < first * 10000 + second * 100 + third <= MOST_CODE:
        raise Wrong(f"from the version {version} no number comes out for Android that is only of it: they are like 1.2.3, from 0.0.1, and the second and the third go up to 99. Or say it with --code, always bigger than the one of before")
    return first * 10000 + second * 100 + third


def manifest(game_id, name, version, tall, code=None):
    code = code_of(version, code)
    way = "fullUser" if tall else "sensorLandscape"
    return f"""<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="{game_id}" android:versionCode="{code}" android:versionName="{version}">
    <uses-sdk android:minSdkVersion="{LEAST}" android:targetSdkVersion="35" />
    <uses-feature android:name="android.hardware.vulkan.version" android:version="0x400003" android:required="true" />
    <uses-feature android:name="android.hardware.touchscreen" android:required="false" />
    <uses-feature android:name="android.hardware.gamepad" android:required="false" />
    <uses-permission android:name="android.permission.VIBRATE" />
    <uses-permission android:name="android.permission.INTERNET" />
    <application android:label="{escape(name, {'"': "&quot;"})}" android:icon="@drawable/icon" android:theme="@android:style/Theme.NoTitleBar.Fullscreen"
        android:allowBackup="true" android:appCategory="game" android:hardwareAccelerated="true" android:extractNativeLibs="true" android:enableOnBackInvokedCallback="false">
        <meta-data android:name="SDL_ENV.SDL_ANDROID_TRAP_BACK_BUTTON" android:value="1" />
        <activity android:name="org.libsdl.app.GameActivity" android:exported="true" android:alwaysRetainTaskState="true" android:launchMode="singleInstance"
            android:screenOrientation="{way}" android:preferMinimalPostProcessing="true"
            android:configChanges="layoutDirection|locale|grammaticalGender|fontScale|fontWeightAdjustment|orientation|uiMode|screenLayout|screenSize|smallestScreenSize|keyboard|keyboardHidden|navigation">
            <intent-filter>
                <action android:name="android.intent.action.MAIN" />
                <category android:name="android.intent.category.LAUNCHER" />
            </intent-filter>
        </activity>
    </application>
</manifest>
"""


def key_for(have, folder):
    """A key of this folder, only for trying the game. To give it to people, each one needs their own, which is never lost: see docs/guide.md."""
    key = folder / "try.keystore"
    if not key.exists():
        run("making a key", have["java"] / f"keytool{END}", "-genkeypair", "-keystore", key, "-alias", "try", "-storepass", "android", "-keypass", "android", "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000", "-dname", "CN=Only for trying")
    return key


def make(source, target, assets, work, to, name, game_id, version, tall, icon, notices, abis, more=(), key=None, code=None):
    """All of it. The package is left in `to`."""
    have = tools()
    game_id = ".".join(re.sub(r"[^a-zA-Z0-9_]", "_", p) for p in game_id.split("."))
    work.mkdir(parents=True, exist_ok=True)
    libraries = {abi: compile_game(have, source, work / abi, abi, target, more) for abi in abis}
    android = have["platform"] / "android.jar"
    for old in ("classes", "res"):
        shutil.rmtree(work / old, ignore_errors=True)
    (work / "classes").mkdir()
    (work / "res/drawable-nodpi").mkdir(parents=True)
    run("javac", have["java"] / f"javac{END}", "-nowarn", "-source", "11", "-target", "11", "-encoding", "UTF-8", "-cp", android, "-d", work / "classes", *sorted(SDL.glob("*.java")), ENGINE / "tools/android/GameActivity.java")
    java_tool(have, "d8", "--release", "--min-api", LEAST, "--lib", android, "--output", work, *sorted((work / "classes").rglob("*.class")))
    (work / "res/drawable-nodpi/icon.png").write_bytes(bigger_icon(icon))
    (work / "AndroidManifest.xml").write_text(manifest(game_id, name, version, tall, code), encoding="utf-8")
    aapt2 = have["build"] / f"aapt2{END}"
    run("aapt2", aapt2, "compile", "--dir", work / "res", "-o", work / "res.zip")
    run("aapt2", aapt2, "link", "-o", work / "base.apk", "-I", android, "--manifest", work / "AndroidManifest.xml", work / "res.zip")
    with zipfile.ZipFile(work / "base.apk", "a", zipfile.ZIP_DEFLATED, compresslevel=9) as apk:
        apk.write(work / "classes.dex", "classes.dex")
        for abi, library in libraries.items():
            apk.write(library, f"lib/{abi}/libmain.so")
        for path in sorted(p for p in assets.rglob("*") if p.is_file()):  # inside assets/, Android looks for the same paths as the others
            apk.write(path, f"assets/assets/{path.relative_to(assets).as_posix()}")
        apk.writestr("assets/LICENCES.txt", notices)
    run("zipalign", have["build"] / f"zipalign{END}", "-f", "-P", "16", "4", work / "base.apk", work / "even.apk")
    to.parent.mkdir(parents=True, exist_ok=True)
    if key:  # the password goes by the environment, where nobody else sees it
        os.environ["CINDIE_KEY"] = key[1]
    java_tool(have, "apksigner", "sign", "--ks", key[0] if key else key_for(have, work), "--ks-pass", "env:CINDIE_KEY" if key else "pass:android", "--out", to, work / "even.apk")
    java_tool(have, "apksigner", "verify", to)
    pathlib.Path(str(to) + ".idsig").unlink(missing_ok=True)
    return game_id


def open_in_phone(package, game_id):
    """Installs it in the phone that is plugged in, and opens it."""
    adb = tools()["sdk"] / f"platform-tools/adb{END}"
    there = [l.split()[0] for l in run("adb", adb, "devices").splitlines()[1:] if l.strip().endswith("device")]
    if len(there) != 1:
        raise Wrong(f"there are {len(there)} phones plugged in, and there has to be one. In the phone, turn on USB debugging, in its developer options, and say yes when it asks")
    run("installing it", adb, "install", "-r", package)
    run("opening it", adb, "shell", "am", "start", "-n", f"{game_id}/org.libsdl.app.GameActivity")
    for _ in range(20):
        time.sleep(0.5)
        if subprocess.run([str(adb), "shell", "pidof", game_id], capture_output=True, text=True).stdout.strip():
            return "it is open in the phone"
    raise Wrong("it is installed, but it does not stay open: adb logcat says why")
