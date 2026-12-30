# Notes on matching

All compared functions of 1.06 match, and all code and data in the linked executable stand at their original addresses. `ws compare dune2000` gives the current
figures. The only bytes that differ from `DUNE2000.DAT` are time stamps: 4 in the file header and 72 in the resources.

## File names and borders from 1.02

The US version of 1.02 was linked in one alphabetical list of files, so it shows between which names a file stood.

- `wchat`, `network` and `surferror` fit their places there. The names are ours.
- `patch.cpp` holds only the ATL implementation. In 1.02 that code stands between `particle` and `pathfind`, away from `wchat`. The name fits the place, and
  nothing else supports it.
- `FileFatal` stands with the functions of `error.cpp`, apart from the rest of `file.cpp`.

## Declarations count

VC5 orders registers and operands by its internal declaration numbers. A function depends on how many declarations stand before it, and some depend on the
total in the file. So adding or removing an include, a declaration, a local or a cast can break functions that the change does not touch. Compare the whole
file after every edit, headers included.

The include lists were chosen so that the counts fit. They are plausible, but another list with the same count would match as well, so they are not evidence
for the original includes.

## Functions that the linker drops

LINK 5 sorts all functions before it merges identical ones, including those it then drops because nothing calls them. So functions that are not in the
executable still decide which copy of a merged function stays, and the order of the imports. The original had such functions, and we do not know what they were.

- Seven short functions stand in for them, marked `// FORCED: stands in for a function the linker dropped`. Their contents are made up: only their size and
  what they call matter.
- `SetWaitingGroupsToGuard`, `DoBuildingTest` and `CheckForPower` in `ai.cpp` come from the PlayStation version. As ordinary functions they disturb the merging.
  As unused `inline` functions they leave no code, but their declarations still count.

## Order of uninitialized variables

VC5 places the uninitialized variables of a file by a hash of their names, and variables with `= 0` or `= {0}` after them in source order. The first variables of
`setup.cpp` and `wchat.cpp` were uninitialized in the original, and most of our names for them do not have the right hash. `bss_suffixes.toml` gives each
of these names a suffix that has it. The build passes the suffixes as options and takes them out of the objects again, so the source, the map and the
comparison show the plain names. When you rename one of these variables, its entry has to change too. With the original name it would need no entry.

## Open question in `CListBox::Draw`

The second `switch (gViewingType)` has a `default:` with a statement that changes nothing, written as `textOffset += 0`. The original must have had one:

- Its jump table starts at `eViewingTop` (0), although that case does nothing. Without code in `default:`, VC5 leaves the case out of the table.
- Without a `default:` the registers of the whole block come out differently.

VC5 removes the statement, so the executable does not show what it was. An assignment of a variable to itself gives the same code. An empty statement, a
`break` alone and an unused local do not.
