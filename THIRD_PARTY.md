# What is made by others

| What | Where | Licence |
|---|---|---|
| [SDL](https://github.com/libsdl-org/SDL) 3.4.22 | `third_party/SDL`, a submodule | zlib |
| [stb](https://github.com/nothings/stb): `stb_image`, `stb_image_write`, `stb_truetype` and `stb_vorbis` | `third_party/stb` | MIT or public domain, as you prefer |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) 15.2.0, only what is needed to put letters in their place | `third_party/harfbuzz` | MIT, in its old words |
| [Monocypher](https://github.com/LoupVaillant/Monocypher) 4.0.3, only in games with the `online` module | `third_party/monocypher` | CC0 1.0 or BSD 2-Clause, as you prefer |
| [QR Code generator](https://github.com/nayuki/QR-Code-generator) 1.8.0, by Project Nayuki, only in games with the `phones` module | `third_party/qrcodegen` | MIT |
| [Box2D](https://github.com/erincatto/box2d) 3.2.0, by Erin Catto, only in games with the `physics` module | `third_party/box2d`, its `src` and its `include` | MIT |
| Instruments of [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE), cut and tuned | `examples/music/assets/instruments`, and the sounds of the examples | CC0 1.0 |
| [Archivo](https://github.com/Omnibus-Type/Archivo), two weights with fewer letters | `art/fonts`, and `assets/fonts` of some examples and of the games that start with smooth letters | SIL Open Font License 1.1, in the `OFL.txt` that goes with it |

A game that you make with the engine carries SDL, stb and HarfBuzz inside, the code generator if it uses the phones, and Box2D if it has physics: keep their notices with it. `tools/package.py` does it.
