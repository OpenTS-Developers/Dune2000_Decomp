# Building Dune 2000

The build is described by [`build.vc5.toml`](build.vc5.toml). It lists every source in link order, the compiler, assembler, resource and
linker options, the per-source exceptions and the import libraries. `ws build dune2000` turns it into an NMAKE file in
`local/build/dune2000/native/` and runs that file in this folder, with paths relative to it.

## Commands

From the workspace root (`.\ws.cmd` on Windows), after `ws doctor` passes:

| Command | What it does |
|---|---|
| `ws build dune2000` | compiles what changed (an edited source, or a header or include file it reads) and relinks `Dune2000.exe` |
| `ws build dune2000 --full` | empties the build folder and rebuilds everything |
| `ws unit dune2000 MODULE --into-build [--link]` | compiles one module into that build, where `ws compare` and diffzilla read it |
| `ws unit dune2000 MODULE --worker NAME [--flag F] [--compare]` | builds one module in a private folder, optionally with extra compiler flags |
| `ws compare dune2000` | scores the build against `DUNE2000.DAT` |

MODULE is a module name from the diffzilla project, such as `code/ai` or `moviecode/clear`. diffzilla runs the same commands: opening
`project/` gives a project that is ready to compare, and its **Build one object** command runs `ws unit … --into-build`.

Each link also writes `native/link-inputs.json`, the objects list that diffzilla's linked comparison (**Linked exe**, Ctrl+3) needs for
object scores and for its To do list, which shows code and data out of the original order.

`ws audit dune2000 build` is a full build that also records the receipts (actual commands, objects and COFF records) that the
`source-order` audit reads. `ws audit dune2000 link-inputs` checks the LINK and LIB inputs, the archive members and the resources.

The older versions build the same way: put `dune2000-103`, `dune2000-102` or `dune2000-102i` in place of `dune2000`. `[variant]` in
`patches/*/game.toml` lists what they change in the build ([more](docs/versions.md)).

## Toolchains

| Sources | Tool |
|---|---|
| `code/` (game, MovieCode, NetworkCode) | Visual C++ 5.0, `cl` 11.00.7022 |
| the VQA player, `libs/vqalib/code` in the workspace | Visual C++ 6.0, and MASM for `unvqbuff.asm`; 1.02 and 1.03 use Visual C++ 5.0 and TASM |
| `asm/moviecode/` | TASM 4.0 (OMF objects, which LIB and LINK convert) |
| the VQA codecs, `libs/vqalib/vqm` in the workspace | MASM; 1.02 and 1.03 use TASM |
| `sdk/*.def` | LIB, with a hint object that supplies the decorated export names |

`ws toolchain install dune2000` installs these from the packs or your own media. The options in `build.vc5.toml` reproduce the executable;
they are not a recovered original build profile.

## Notes

- Game objects are LINK inputs in the original code order. The VQA objects are archived in `VQALib.lib` and `VQM.lib`, and LINK
  extracts the members the game refers to; `vertag.obj` is in the archive only.
- `bss_suffixes.toml` lists name suffixes that put uninitialized variables in their original order. The build takes them out of the objects again
  ([notes](docs/matching.md)).
- LINK 5 cannot link objects built with `/Gy`, so the VQA library uses `/Ogityb1` (`/O2` without it), and the debug output is COFF.
- The DirectX import libraries and `dxguid.lib` come from the DirectX 5.2 SDK (`ws toolchain install directx52-sdk`); the import hints in
  the original executable are those of that version.
- Visual C++ 5.0 ships the DirectX 3 headers; the build uses those of the DirectX 5.2 SDK. `dplay.h` and `dplobby.h` are staged in the build
  folder, because the source includes them as `lib/dplay.h` and `lib/dplobby.h`.
- TASM 4 reads quotes literally and turns a long output argument into a listing, so its paths are short, relative and free of spaces.
- `bitblit.asm`, `clear.asm` and `scale.asm` are assembled in a single pass, which reproduces the original jump padding; the other TASM sources use `/m`.
- `LAYOUT_CHECK` static asserts are compiled out of the compared objects. `ws unit` checks them in a separate syntax-only pass
  (`/Zs /DDUNE_LAYOUT_CHECKS`) that writes nothing.
