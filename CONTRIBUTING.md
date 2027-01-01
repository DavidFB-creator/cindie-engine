# Contributing

Thank you for being here. Bugs, ideas, words that are not clear and code are all welcome.

## Before you start

- **A bug:** open an [issue](../../issues/new/choose) with what you did, what happened and what you expected. A picture made with `--shot`, or the keys to get there with `--keys`, is worth a lot.
- **Something small:** go ahead and open a pull request.
- **Something big, or a new module:** open an issue first, so that nobody works for nothing. The engine is small on purpose, and some good ideas will be left out for that reason.

## Your first change

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/YOU/cindie-engine
cd cindie-engine
git switch -c my-change
cmake --preset default          # on Linux, linux instead of default; on a Mac, mac
cmake --build --preset default
ctest --preset default
```

Then:

1. Read [AGENTS.md](AGENTS.md): it is one page, and it has the rules of the code. They are the same for everybody.
2. Make one change in each pull request.
3. Run `bash tools/format.sh`. It needs [uv](https://docs.astral.sh/uv/).
4. If a document says something that is not true any more, change it too, though it is not about your change.
5. If it can be seen, add a picture. If it is a rule or a file that is read, add a test in `tests/`.
6. Push your branch and open the pull request against `main`.

`main` is protected: everything goes in through a pull request, with the builds of Windows, Linux and Mac in green.

## Using AI

It is fine, and the engine is made with that in mind. But you are the one who sends it: read it, run it, and be able to explain it.

## Licence

What you contribute has the same licence as the engine, [MIT](LICENSE). If you add something made by others, say so in [THIRD_PARTY.md](THIRD_PARTY.md); it has to be possible to use it in a game that is sold.
