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
sys.path.insert(0, str(ENGINE / "tools"))
import android  # noqa: E402

with tempfile.TemporaryDirectory() as t:
    t = pathlib.Path(t)

    def called(code, cmake="project(MyGame VERSION 2.3.4)\nengine_game(game ASSETS assets SOURCES main.c)\n", more=None):
        folder = t / "one"
        shutil.rmtree(folder, ignore_errors=True)
        (folder / "src").mkdir(parents=True)
        (folder / "CMakeLists.txt").write_text(cmake, encoding="utf-8")
        (folder / "main.c").write_text(code, encoding="utf-8")
        (folder / "src/more.c").write_text(more or "", encoding="utf-8")
        return package.what_it_is(folder), package.game_of(folder), package.made_with(folder)

    opens = "int main(int argc, char **argv) { return engine_run(&GAME, argc, argv); }\n"
    who, _, made = called('static const Game GAME = {.id = "dev.me.one", .name = "My game"};\n' + opens, "project(MyGame)\nengine_game(game ASSETS assets SOURCES main.c)\n")
    check(who == ("My game", "0.1.0", "MyGame") and made["target"] == "game", f"its id can go before its name, and its version can be missing: {who}")
    who, game, _ = called('static const Game GAME = {\n    .name = "My game",\n    .gfx = {.font = {"a", "b"}, .tall = true},\n    .id = "dev.me.one"};\n' + opens)
    check(who == ("My game", "2.3.4", "MyGame") and game["id"] == "dev.me.one" and game["tall"], f"and there can be anything between them: {who}")
    other = 'static const Thing SWORD = {.name = "Sword", .id = "x"};\nstatic const Game TEST = {.name = "A test", .id = "dev.me.test"};\n'
    who, game, _ = called(other + '// static const Game GAME = {.name = "Old name"};\n' + opens, more='const Game GAME = {.name = "Two " "parts, {and} \\"more\\"", /* .id = "no" */ .id = "dev.me.two", .icon = "art/i.png"};\n')
    check(who[0] == 'Two parts, {and} "more"' and game["id"] == "dev.me.two" and game["icon"] == "art/i.png", f"of several, and with comments, it is the one that is opened: {who} {game}")
    who, _, _ = called('#define NAME "Mine"\nstatic const Game GAME = {.name = NAME, .id = "dev.me.three"};\n' + opens, '# project(Old VERSION 9.9)\nproject("MyGame"\n  VERSION 1.0\n  LANGUAGES C)\nengine_game(game\n  ASSETS files SOURCES main.c)\n')
    check(who == ("MyGame", "1.0", "MyGame"), f"what cannot be read is taken from the project, without its comments: {who}")
    check(all(package.game_of(one.parent)["name"] and package.game_of(one.parent)["id"].startswith("dev.cindie.") for one in (ENGINE / "examples").glob("*/main.c")), "all the examples are read")

    def number(version, code=None):
        try:
            return android.code_of(version, code)
        except android.Wrong:
            return None

    versions = ["0.0.1", "0.0.99", "0.1.0", "0.1.1", "0.1.99", "0.2.0", "0.99.99", "1.0.0", "1.2.3", "12.0.1"]
    codes = [number(v) for v in versions]
    check(codes == sorted(set(codes)) and number("0.1.0") == 100 and number("1.2.3") == 10203 and number("2.0") == 20000, f"for Android each version has its number, bigger each time, and those of before are the same: {codes}")
    check([number(v) for v in ("0.0.0", "0.1.100", "1.100.0", "1.0.0-beta", "1.2.3.4", "")] == [None] * 6 and number("0.1.100", 777) == 777 and number("1.0", 0) is None, "one that would be taken for another one is not made, and it can be said by hand")
    check('versionCode="777"' in android.manifest("a.b", "N", "0.1.100", False, 777), "and that one is the one that goes in")

    # each one asks for a package of its own
    real, mcp.Job = mcp.Job, None

    class Done:
        """Something that is being packaged, or that has ended."""

        def __init__(self, folder, orders):
            self.folder, self.code, self.lines, self.over = folder, 0, [" ".join(orders[0][2:])], mcp.threading.Event()
            self.over.set()

    mcp.Job = Done
    game = t / "one"
    check("--android" not in mcp.package(str(game))[0] and "--android" in mcp.package(str(game), android=True)[0], "who asks for Android is given the one of Android")
    mcp.packing = Done(game, [["python", "package.py", "windows"]])
    mcp.packing.asked = (game.resolve(), False, False, False)
    check("--android" in mcp.package(str(game), android=True)[0], "also if the other one ended and nobody came back for it")
    mcp.packing = Done(game, [["python", "package.py", "windows"]])
    mcp.packing.asked = (game.resolve(), False, False, False)
    mcp.packing.over.clear()
    try:
        said = mcp.package(str(game), android=True)[0]
    except mcp.Wrong as e:
        said = str(e)
    check("something else is being packaged" in said and mcp.packing and not mcp.packing.over.is_set(), "and while one is being made, another one waits for its turn")
    mcp.packing.over.set()
    check("windows" in mcp.package(str(game))[0] and mcp.packing is None, "which is then given to who asked for it")
    mcp.packing = Done(game, [["python", "package.py", "x"]])
    mcp.packing.asked, mcp.packing.code = (game.resolve(), False, False, False), 1
    try:
        mcp.package(str(game))
        said = "fine"
    except mcp.Wrong as e:
        said = "failed"
    check(said == "failed" and mcp.packing is None, "one that fails is said, and does not stay in the way")
    mcp.Job = real

    # what is taken out of open/ is not given to anybody
    rules = (ENGINE / "CMakeLists.txt").read_text(encoding="utf-8")
    rules = rules[rules.index("function(engine_game NAME)") :]
    rules = rules[: rules.index("endfunction()") + len("endfunction()")]
    project, out = t / "open", t / "open/build"
    (project / "assets/open/deep").mkdir(parents=True)
    for name in ("map.txt", "open/old.txt", "open/deep/kept.txt"):
        (project / "assets" / name).write_text(name, encoding="utf-8")
    (project / "main.c").write_text("int main(void) { return 0; }\n", encoding="utf-8")
    pack = next(mcp.build_folder(ENGINE, False).glob(f"pack{'.exe' if os.name == 'nt' else ''}"))
    (project / "CMakeLists.txt").write_text(f"cmake_minimum_required(VERSION 3.24)\nproject(one VERSION 1.0 LANGUAGES C{' RC' if os.name == 'nt' else ''})\nadd_library(engine INTERFACE)\nadd_executable(pack IMPORTED)\nset_target_properties(pack PROPERTIES IMPORTED_LOCATION \"{pack.as_posix()}\")\n{rules}\nengine_game(game ASSETS assets SOURCES main.c)\n", encoding="utf-8")

    def built_again():
        for order in (["cmake", "-S", str(project), "-B", str(out), "-G", "Ninja"], ["cmake", "--build", str(out)]):
            code, said = mcp.run(order, project, 120)
            if code:
                print(said)
        return {p.relative_to(out / "game/assets").as_posix() for p in (out / "game/assets").rglob("*") if p.is_file()}

    first = built_again()
    (project / "assets/open/old.txt").unlink()
    (project / "assets/open/new.txt").write_text("new", encoding="utf-8")
    second = built_again()
    shutil.rmtree(project / "assets/open")
    check(first == {"data.pak", "open/old.txt", "open/deep/kept.txt"} and second == {"data.pak", "open/new.txt", "open/deep/kept.txt"} and built_again() == {"data.pak"}, f"what goes out of open/ goes out of what is given: {first} {second}")

    # the instructions for GitHub
    def git(*args, where):
        return subprocess.run([package.git_program(), "-C", str(where), "-c", "user.name=a", "-c", "user.email=a@a", *args], capture_output=True, text=True, check=True).stdout.strip()

    engine, home = t / "engine", t / "home.git"
    (engine / "tools").mkdir(parents=True)
    shutil.copy(ENGINE / "tools/release.yml", engine / "tools/release.yml")
    git("init", "-q", "-b", "main", where=engine)
    git("init", "-q", "--bare", str(home), where=t)
    git("add", ".", where=engine), git("commit", "-qm", "one", where=engine)
    git("remote", "add", "origin", home.as_posix(), where=engine), git("push", "-q", "origin", "main", where=engine)
    git("remote", "set-url", "origin", "https://github.com/some/engine.git", where=engine)
    real, package.ENGINE = package.ENGINE, engine
    flow = game / ".github/workflows/release.yml"

    def asks():
        try:
            package.github(game, "My game")
            return ""
        except SystemExit as e:
            return str(e)

    which = git("rev-parse", "HEAD", where=engine)
    check(not asks() and which in flow.read_text(encoding="utf-8") and not asks(), "the instructions say which engine they use, and can be written again")
    mine = flow.read_text(encoding="utf-8").replace("timeout-minutes: 30", "timeout-minutes: 5")
    flow.write_text(mine, encoding="utf-8")
    check("has not been touched" in asks() and flow.read_text(encoding="utf-8") == mine and which in (game / "build/release.yml").read_text(encoding="utf-8"), "if somebody has changed them, they stay as they are")
    flow.unlink()
    (engine / "tools/release.yml").write_text((ENGINE / "tools/release.yml").read_text(encoding="utf-8") + "# mine\n", encoding="utf-8")
    check("1 files have been changed" in asks() and not flow.exists(), "and with an engine that has changes that are not in GitHub, it is said")
    git("commit", "-qam", "two", where=engine)
    check("has not been uploaded" in asks(), "nor with one that has not been uploaded")
    package.ENGINE = real
if os.name == "nt":
    head = package.imported(built / "floe.exe")
    check("KERNEL32.dll" in head and all(package.OF_WINDOWS.match(n) for n in head) and not package.OF_WINDOWS.match("libgcc_s_seh-1.dll"), "it is known what a program needs")
sys.exit(bool(bad))
