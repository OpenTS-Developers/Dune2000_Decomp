# Dune2000_Decomp

A matching decompilation of *Dune 2000* for Windows, version 1.06 US: source written to compile, with the original Microsoft Visual C++ 5.0,
back into the code of the shipped `DUNE2000.DAT`. The same source also builds [versions 1.03 and 1.02](docs/versions.md).

The source in `main` builds the original 1.06 executable byte for byte, apart from its time stamps.

This is not an original Intelligent Games, Westwood Studios or Electronic Arts source release, and OpenTS is not affiliated with or endorsed by
Intelligent Games or Electronic Arts. Portions are derived from the [Command & Conquer](https://github.com/electronicarts/CnC_Tiberian_Dawn),
[Red Alert](https://github.com/electronicarts/CnC_Red_Alert) and [Generals Zero Hour](https://github.com/electronicarts/CnC_Generals_Zero_Hour) sources
released by Electronic Arts.

## Reading the source

Intelligent Games wrote the game for Westwood Studios on top of Westwood's libraries, so there are two styles of code. The game's own code uses
names such as `CEnemyAI`, `fHouseID` and `gGameState`. Library code, such as movies, networking and parts of the drawing, keeps Westwood's
style (`BufferClass`, `Game_Time`). The movie player is in [VQALib_Decomp](https://github.com/OpenTS-Developers/VQALib_Decomp), shared with the other games.

**Addresses.** The comment above a definition gives its address in the executable. `NO_OUT_OF_LINE_COUNTERPART` marks one that has no code of its own there.

**Names.** Few original names survive in the executable. Names come from its strings, from released Westwood source where the code is shared, and otherwise
from what the code does. A name such as `unknown0014` means that the purpose is not known yet.

**Line numbers.** The executable records the line of each `Random` and `assert` call. The `#line` directives reproduce those numbers, and long
statements stay on one line for the same reason.

**The PlayStation version** has helped to recover this source. Code under `#ifdef PSX` comes from it and is not part of the Windows game
([more](docs/psx.md)).

**Odd-looking code.** Some code is written the way it is because the compiler gives different output for the natural form. Do not tidy it without
comparing the result. These notes mark it and other places that need care:

| Note | Meaning |
|---|---|
| `FORCED:` | written only to reproduce the original code; the natural form or the reason follows the colon |
| `DECOMP` | explains a choice made in the reconstruction |
| `#BUG` | a fault in the original game, kept as it was |
| `#TODO` | needs more work |

[Notes on matching](docs/matching.md) explains the less obvious cases.

## Building

The source builds inside [Decomp_Workspace](https://github.com/OpenTS-Developers/Decomp_Workspace), which installs the compilers and the original
executable and holds the shared tools and rules. Follow its quick start, then run these from the workspace root:

```powershell
.\ws.cmd build dune2000
.\ws.cmd compare dune2000
```

`ws compare` scores the build against the original and prints the current totals. Both take `dune2000-103`, `dune2000-102` or `dune2000-102i` for an
older version. [BUILDING.md](BUILDING.md) describes the build itself.

## Contributing

Fork the repository and open a pull request against `main`. Compare before and after your change: every function that matched should still match.
An edit to a header, or even one more declaration, can change functions elsewhere.

The [game profile](AGENTS.md) has the conventions and findings for this game, and [Decomp_Rules](https://github.com/OpenTS-Developers/Decomp_Rules) the method.

## Game data

The executable's own resources (icon, dialogs, strings and version information) are included because the build needs them; no other game assets
are. A legitimate copy of *Dune 2000* is required to run a compiled game.

## Acknowledgments

The reconstruction was created by ZivDero, tomsons26, and the OpenTS contributors, with contributions and support from gruntlord5.

## License

GPL-3.0-or-later. Files derived from Electronic Arts source carry its copyright notice and the additional terms under GPL Section 7; see
[LICENSE.md](LICENSE.md).
