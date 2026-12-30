# Dune 2000 game profile

Read this before any Dune 2000 reconstruction, matching, mapping or data work, together with the shared rules ([rules/core.md](https://github.com/OpenTS-Developers/Decomp_Rules/blob/main/core.md))
and the VC5 compiler pack ([rules/compilers/vc5/](https://github.com/OpenTS-Developers/Decomp_Rules/tree/main/compilers/vc5)). Source and mapping work also reads
[names and source (`rules/core/names-and-source.md`)](https://github.com/OpenTS-Developers/Decomp_Rules/blob/main/core/names-and-source.md) and the workflow, export-repair and module-data skills.

## Binary

`DUNE2000.DAT`, version 1.06 US: x86 Windows, image base `0x400000`, image size `0x4d5000`, 999,936 bytes,
SHA-256 `51082bd7306b5e76b93fc694fc6455ce1704140918f9abe2d42394682b85e8f2`. Keep original image bytes intact.
The executable never enters this repository; `ws originals install dune2000` puts it in the workspace's `local/originals/dune2000/`.

## Where things live

| What | Where |
| --- | --- |
| Source | this repository: `code/`, `asm/`, `sdk/`, [build.vc5.toml](build.vc5.toml) (the build), [BUILDING.md](BUILDING.md) |
| Native diffzilla metadata | `project/` (diffzilla files only; it rejects unknown files) |
| Game description for `ws` | [game.toml](game.toml) |
| Configuration | `config/`: the reference export and the module layout |
| Builds, workers, reference, toolchains | workspace `local/`: `build/dune2000/`, `workers/dune2000/NAME/`, `ref/dune2000/`, `toolchains/` |

Each module change repairs both its source and its native metadata.

## Toolchain

The game and MovieCode build with VC5 (CL 11.00.7022, LINK/LIB 5.00.7022, NMAKE 1.62.7022, VS97 Enterprise disc 3); VQALib C++ builds with VC6;
TASM 4.0 builds the MovieCode assembly and MASM the VQA assembly. The SP3 linker links 1.02 US. Rules: [rules/compilers/vc5/](https://github.com/OpenTS-Developers/Decomp_Rules/tree/main/compilers/vc5).
Run `ws toolchain check dune2000` before builds. The original compiler profile is
unproved: establish the toolchain and flags per module. Tiberian Sun compiler observations are leads for VC5, not verified VC5 rules.
Build: `ws build dune2000` (incremental; `--full` rebuilds); one module into the build: `ws unit dune2000 MODULE --into-build`; isolated:
`ws unit dune2000 MODULE --worker NAME [--flag F] --compare`. Receipts for the source-order audit: `ws audit dune2000 build`.
TASM 4 needs short relative paths without spaces: a long output argument produces a `.LST` instead of the object and still reports success.
Debug (CodeView) allocations change later inline IDs and code; keep the selected build options.
The original was built without `/Ob2` (with it, matching functions stop matching), so a plain `static` function is never
inlined: a .cpp helper is `static inline` where the original has it expanded, plain `static` where it is called.

For cross-platform evidence, see [PlayStation compiler probes](docs/psx.md). The PSX tools are optional.

## Conventions

The shared [source conventions (`rules/core/source-conventions.md`)](https://github.com/OpenTS-Developers/Decomp_Rules/blob/main/core/source-conventions.md) apply. Dune's own:

- Layout: function and new class braces on the next line, control braces on the same line (`} else {`); compact one-line leaves stay where
  the module uses them. Indent with tabs, never spaces. Donor and SDK files keep their own style.
- Do not wrap long statements: the line numbers recorded in `Random(__FILE__, __LINE__)` and `assert(x)` calls show the original's lines. `#line` names the
  original path once above the includes, gives the recorded number above a call and returns to the file's own number below it.
  `tools/check-lines.py --rewrite` corrects the own numbers after an edit.
- [Older versions](docs/versions.md) share the source: guard only real differences.
- Comments: no prose in source. Allowed are the address comment above a definition, never above a declaration (`// 0x004BE350`, `// 0x0041B250 / 0x0041B610`
  for folded bodies, `// ADDRESS_UNRESOLVED`, `// NO_OUT_OF_LINE_COUNTERPART`), the markers `/// #DECOMP <reason>`, `// FORCED: <natural form>`, `/// #BUG`,
  `/// #TODO` and `/// #INST` (only for a template instantiated on purpose), commented-out code, and the EA notice at the top of imported files. A global or
  field that keeps its address name also gets one short line saying what is known (`// 0x004DFB00 Never referenced.`, `u4 unknown0014; // InitOrder sets it to
  2000; never read.`): facts only, no guesses about purpose.
- Choose the family first. The game code is by Intelligent Games (IG) and uses Westwood libraries.
  The Westwood libraries keep their donor names and style (`BufferClass`, `GraphicViewPortClass`, `Game_Time`,
  `WinsockInterfaceClass`, `VQA_*`; VQALib is a donor library); SDK, CRT and WOLAPI names (`CHAT_USER_*`, `CHAN_MODE_*`) stay as they are.
- Inferred IG names: globals and file statics `g` + PascalCase; constants `k` + PascalCase as object-like `#define`s (not `const int` or
  anonymous enums), keeping literal types and suffixes; records `T` + PascalCase (no `s`/`S` prefix); recovered Dune classes `C` + PascalCase;
  enum tags `e` + domain; object members `f` + PascalCase, plain record fields and locals lowerCamelCase; functions verb-led PascalCase.
  British spelling (`Colour`, `Centre`). Proved spellings win (`fHouseID`, `gRES_PATH`, `WIGNET_NONE`, typos such as `FindNewPositonForBuilding`).
- Enum values: keep proved spellings and explicit original values; extend the domain's family (`es...` states and orders, `Anim...`,
  `GameState...`, `GameType...`); otherwise `e` + domain + meaning. Bit flags use reviewed CAPS families by storage domain (`UFLAGS_`,
  `BFLAGS_`, `CFLAGS_`, template `UTFLAGS_`/`BTFLAGS_`, `EXPLOSIONFLAGS_`, `AIGROUPFLAGS_` ...) with hex values; unknown bits are `UNKNOWN`
  plus the fixed-width mask. A mask outside VC5's signed-int enum range stays an unsigned `#define`. Equal numbers in different domains are not
  aliases. Naming never widens a field or changes a parameter type.
- Unknown fields: `unknown0AE4` in plain records, `fUnknown0AE4` in objects (hex offset, four digits or more), after investigation.
- Module names are compact without underscores (`mousestate`, `soscodec`); `buffer_` and `wnd_file` are retained spellings.
- Call the POSIX names (`itoa`, `strcmpi`, `strnicmp`), not the underscored ones: the original link reached the CRT through OLDNAMES.
- Prefer `sizeof` and derived expressions over a constant that repeats a size. Write layout assertions as `LAYOUT_CHECK(Name, condition);`
  (`layoutcheck.h`), never a bare typedef: typedefs, `sizeof` and `offsetof` cost VC5 front-end IDs. An include-order or prototype move
  kept for a measured gain is marked `/// #DECOMP`; `volatile` is a marked last resort.
- Data order is matched. `.bss` globals carry an explicit zero initializer (`= 0`, `= {0}`) and are declared in ascending original VA, so VC5 emits them in
  declaration order instead of its name-hash order. The first variables of `setup.cpp` and `wchat.cpp` are the exception: they have no initializer, and
  `bss_suffixes.toml` gives their names the original order ([notes](docs/matching.md)). A function the linker drops may stay in the PC build when the original keeps its constants
  (`GetMyBaseWaypoint`) or its declaration count (`BuildingUpdateIdleBarrel`, two-argument `CanUnitAttackBuilding`). Keep the other PSX-only bodies and
  declarations under `PSX`, marked with the PSX address: compiling them on PC costs exact matches in other units.
- Every source file starts with the OpenTS banner; the form with the Electronic Arts lines is for files derived from released source.
- One owning header per module; definitions in ascending original VA with address comments. Explicit incomplete stubs live in their owner
  module; `ws compare dune2000` lists them with the other functions below 100%.

## Current status

- Every compared function matches ([notes](docs/matching.md)). `ws compare dune2000` reports the current figures.
- The build options reproduce the code but are not a recovered original profile.
- The rebuilt game has had little testing.
