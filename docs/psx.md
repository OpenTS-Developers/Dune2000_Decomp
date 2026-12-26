# Using the PlayStation build to investigate PC mismatches

The probes use Psy-Q 4.4 and GCC 2.8.1-psx with `-O2 -G8 -mips1`. The SDK and compiler family have independent evidence.
The exact SN compiler build and assembler version remain inferred. The PC target is still DUNE2000.DAT 1.06 US with VC5.

## Running a probe

Use the optional `psx-probe` component from the workspace root on Windows with WSL2 (tested with Ubuntu 24.04 x86-64,
Python 3 and support for 32-bit Linux executables). It is outside the desktop setup and build. No PSX image is needed to compile.

```powershell
.\ws.cmd toolchain install psx-probe
.\ws.cmd toolchain check dune2000 --tool psx-probe
.\ws.cmd run dune2000 psx-probe games/dune2000/tools/psx/psx-probes.c -o local/scratch/psx/probes.s
.\ws.cmd run dune2000 psx-probe games/dune2000/tools/psx/psx-probes.c -o local/scratch/psx/probes.o
python games/dune2000/tools/psx/check-psx.py local/scratch/psx/probes.o
```

The install command expects `local/packs/psx-probe.zip` or a published pack. To bootstrap from public upstream archives instead,
use the three URLs and SHA-256 values in `toolkit/toolchains/psx-probe.toml`. Extract the GCC archive under `2.8.1-psx/`,
the contents of the maspsx ZIP's top directory under `maspsx-src/` and the Ubuntu package payload under `binutils/` in one local directory.
Run `ws toolchain install psx-probe --from <directory>`, then `ws toolchain pack psx-probe`. The installer checks each file.
Keep binaries and packs outside Git.

Use a self-contained .c or .cpp file, or preprocessed .i or .ii. Output .s is the compiler listing. Output .o is a little-endian MIPS ELF
object produced through [maspsx](https://github.com/mkst/maspsx) in ASPSX 2.81 mode with -G8 and GNU as with -G0.
The component omits proprietary headers, libraries and the PSX linker. Use -O1 or -O3 to vary optimization.

## Scoring the game source on PlayStation

```powershell
python -B games/dune2000/tools/psx/score-psx.py "path\to\DUNE.EXE.idb" [--module unit]
```

[score-psx.py](../tools/psx/score-psx.py) reads [the inventory](../tools/psx/psx-inventory.csv), compiles one translation unit for each module of the current source tree with
`ws run dune2000 psx-probe`, and compares each function with the program. The IDB reader accepts the two known save layouts after verifying the hash of the
segment. For another layout, export the bytes at 0x80019000 through 0x8008844F and pass that file. Unchanged modules are not compiled again.

- `local/scratch/psx-<tree>/scores.csv` has one row for each function, next to the generated source and object of each module.
- Exact means equal length and equal words, with every relocated address agreeing: internal jumps, functions of the inventory, the known data
  addresses in the script, and one address for each other symbol throughout the program.
- Similarity is the share of matching 32-bit words (SequenceMatcher without autojunk), with address fields masked. It ranks work and proves nothing.
- An inventory row gives the PSX address and size, and the PC address or, without one, the PSX address in the source comment. The rows are inferred
  correspondences. Review callers and operands before relying on one. The survey does not discover functions.
- The source in code/ is not changed. What differs on PSX is in two files: [psx-compat.h](../tools/psx/psx-compat.h) (Windows declarations, removed debug calls, GetSide
  and GetUnit without their range checks, Random as rand) and [psx_layout.py](../tools/psx/psx_layout.py) (member order and widths of 12 records, array limits, one-byte
  enumerations). The compiler checks the record sizes and the anchor offsets named there. Fields placed only by sequence among bytes are provisional.

The program has a second version of much of the code: platform calls, sound, drawing and some constants differ, so many functions cannot become exact. On
2026-12-26, 422 of the 435 paired functions (203,312 of 229,272 bytes) were exact.

## What GCC tells and what it hides

- A function does not depend on what stands before it. 1 to 5,000 extra declarations in front of world and unit leave every function the same.
  VC5 changes registers with that number, so a form that is exact on PSX can still be off on PC because of the number alone.
- GCC turns a loop round (test at the bottom) only when its body has no declaration at its top level. This shows where locals were declared.
- The order of declarations, u1 or s4 for a counter, `x + rows[y]` or `rows[y] + x`, one object variable or two, and early return or else all change the code.
- An inline function and the same statements written out give the same code. Only its parameters as extra locals can be told apart. So PSX cannot prove an
  inline helper, but it can speak against one when the written-out form scores higher.
- Functions keep the source order. A function that nothing calls stays in the program, unlike on PC.

## Functions without a PC counterpart

21 inventory rows have no PC address: 12 AI routines, three in main and two each in unit, side and world. Fifteen are guarded by PSX, declarations
included, and stay out of the PC build. SetWaitingGroupsToGuard, DoBuildingTest and CheckForPower are inline on PC, where nothing calls them, and the scoring
script removes the word. GetMyBaseWaypoint, BuildingUpdateIdleBarrel and the two-argument CanUnitAttackBuilding compile on PC. Their
definitions carry the PSX address. Keep the PC addresses blank unless the PC executable supplies evidence for them. Other uncalled routines without source
stand at 0x8002B810 (after the AI code), 0x80041584, 0x800415F0, 0x800416CC and 0x80041898 (main), 0x8004865C (world, clears the active flag of one side),
0x8004B23C, 0x8004B308 and 0x8004B320 (end of world). GetSide itself has no copy on PSX. All callers have it expanded.

## Comparing records

| PSX evidence | Layout consequence |
|---|---|
| AddSkirt, 0x80044360 | Eight-byte cells, flags at 0, tile at 4 and 16-bit row indices. |
| CSide::Init, 0x800446B4 | Side stride 0xCAC, unit head at 0x4F0, shared pool of 1,200 objects at 0x800B9938 with stride 0x84. |
| ModelAddUnit and ModelAddBuilding, 0x8004B714 and 0x8004C4A8 | Position first, byte states, unit flags at 0x28 and building type at 0x2F. |
| GetNextSquare, 0x8002DEBC | Route offsets 0x3D and 0x49 include the minus one in the index. The arrays begin at 0x3E and 0x4A. |
| InitAI and GetPercentage, 0x8001F000 and 0x800241A0 | AI stride 0x1A84, 100 initial positions followed by groups at 0x6A4. |
| GenerateBuildUnitPickOrder and AddOrderQueueEntry, 0x80050D90 and 0x80054C8C | Order payload of 108 bytes, type at 23 and index list at 26. |

The free list and object array are shared by all sides. Desktop statistics and packet fields without a known slot are unbound static members, so a function
that uses them cannot become exact. The return stub at 0x800484D4 is ClearRefund. The PSX small-data base is 0x80176938.

## Using a finding on PC

Isolate one question about a type, expression, call or loop, and check the PlayStation counterpart by its callers and operands. Then test the PC change
against the x86 original with `ws unit dune2000 MODULE --worker NAME --compare`. Most forms carry over: BuildingShootTarget, IsNearBuildingTile, AddSkirt
and IsInRange are exact on both platforms from the same source. Some change other PC functions through the declaration numbers, so compare the whole
module. Several source spellings can yield the same code.

## Evidence

DUNE.EXE IDA .text [0x80019000, 0x80088450) SHA-256 `4df69a7f2cefddfce60578fc31e6960bf7dea17955ed41c366adc4cd2342cc53`.
This identifies the database segment only. The original executable hash was unavailable.

| Probe | PSX VA | Instructions |
|---|---|---:|
| GetFacingFromAngle (RotateFacing45) | 0x8001EC80 | 19 |
| ShouldIBuildNow | 0x800205F8 | 20 |
| FindFirstFreeGroup | 0x80020DB0 | 20 |
| GetPercentage | 0x800241A0 | 32 |
| NumberOfGroupsDoingTask | 0x80026B10 | 26 |
| GetDefendGroupId | 0x8002951C | 31 |
| DistanceBetweenUnits | 0x8002B7D4 | 15 |
| IsInRange | 0x80032890 | 18 |
| AddSkirt | 0x80044360 | 79 |

The checked-in probes reproduce all 260 instructions with the optional pack. The checker resolves local jumps and three HI16/LO16
address pairs and compares nine function hashes. The offsets assume the listed order and lengths. A changed function length can
shift subsequent comparisons. This checks compiler output only, without executing the program.

The initial C probes used explicit receiver pointers, omitted desktop debug calls and returned directly on each facing branch.
At -O2, [old-gcc](https://github.com/decompals/old-gcc/releases) 2.8.0 and 2.8.1 PSX each reproduced six of seven instruction sequences.
2.7.2 CDK and PSX reproduced two each. 2.6.3, 2.91.66 and 2.95.2 PSX reproduced one each.
The caller at 0x80020818 retains a jal to ShouldIBuildNow. A same-unit DoBuildUnits probe retained it at -O2 and inlined it at -O3.
-O1 missed GetPercentage and DistanceBetweenUnits. Separate translation units could also preserve the call.

The .sdata section contains eight-byte strings such as "InitAI\n" including the terminator, while nine-byte "vars.bin" resides in .data.
There are 274 gp-relative loads/stores in [0x80019000, 0x8005A888). All 87 div/divu instructions there are immediately followed by mfhi or mflo.
Leave maspsx division expansion off for these probes. SDK code has checked divisions.

[Relocation-masked Psy-Q signatures](https://github.com/lab313ru/psx_psyq_signatures) from 4.0 through 4.7 favor 4.4.
Only 4.4 matched the five LIBCD objects together (EVENT, SYS, BIOS, ISO9660 and CDREAD). Seven LIBPAD objects and the 12,080-byte
LIBGPU SYS object also matched 4.4 and 4.5. Some LIBGS objects matched older signatures. The
[4.4 tool inventory](https://github.com/mateusgiordani/dw3-decomp-expanded) pairs GCC 2.8.1 with ASPSX 2.79.
The game itself points to 2.80 or later: 12 functions load the address of a small variable of their own module with one addiu from gp, which
maspsx models from 2.80 on. In 2.79 mode the same source gives a lui/addiu pair in each of them. Other modules keep the pair for these variables.
