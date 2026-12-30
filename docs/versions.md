# Versions of the game

One source builds four versions of *Dune 2000*. `ws build` and `ws compare` take the target name.

| Version | Linked | Target | Original | Exact functions |
|---|---|---|---|---:|
| 1.06 US | 10 December 1998 | `dune2000` | `DUNE2000.DAT` | 1,706 of 1,706 |
| 1.03 US | 26 October 1998 | `dune2000-103` | `DUNE2000_103.DAT` | 1,641 of 1,700 |
| 1.02 international | 21 August 1998 | `dune2000-102i` | `DUNE2000_102I.DAT` | 1,503 of 1,639 |
| 1.02 US | 20 August 1998 | `dune2000-102` | `DUNE2000_102.DAT` | 1,489 of 1,639 |

The counts of 1.02 can be one lower in another folder: VC5 then gives `DisableINetLeaveButton` another jump that does the same.

Version 1.06 is the main one: addresses in the source are those of 1.06 unless noted, and a change must not cost it a match. Each older version has its own
target and map in `patches/`.

Setup installs only the 1.06 executable. Builds need no original. To compare an older version, install your own copy of its `DUNE2000.DAT`, for example with
`ws originals install dune2000-103 --from FOLDER`, which looks for the hash in `patches/103/game.toml`. The international file is the German one.

## How the source selects a version

- Every build defines its version: `DUNE_PATCH` is 102, 103 or 106. The US build of 1.02 also defines `DUNE_US`.
- Differences are guarded with plain comparisons: `#if DUNE_PATCH > 102`. Guard only real differences.
- `us4` is for the many values that 1.02 compares unsigned and later versions compare signed.
- `SOURCE_LINE` gives the line that a `Random` or `assert` call records in 1.02, 1.03 and 1.06. `SOURCE_FILE` gives the path. 1.02 US was built in
  `D:\MyProjects\July\code`, the others in `C:\MsDev\Projects\July2000\code`.

## What changed in 1.03

- The network code changed: 1.02 has another check of the DirectPlay version, another layout of orders and another way to set the delay of a game.
- `connect.cpp`, `ipaddr.cpp` and `packets.cpp` are new.
- The players of a tournament game can agree on a draw.
- The game reports version `0x00010001` to Westwood Online, not `0x00010000`.

The two builds of 1.02 differ in the product number that they send to Westwood Online, in registry keys and in the numbers of the chat resources.

## What changed in 1.06

- Some multiplayer maps select their own tileset, such as the Christmas one. In 1.03 the tileset always comes from the mission.
- Stealth Raiders can conceal themselves, and Grenadiers explode when they die.
- The error messages of the Internet connection are gone.
- The movie player is a later one. 1.02 and 1.03 build it with Visual C++ 5.0 and TASM, 1.06 with Visual C++ 6.0 and MASM.

## Link order

The order of the files in the executable shows how the project was organized. 1.02 US links all files in one alphabetical list. The others link the movie files
first, then the network files, then the rest. [Notes on matching](matching.md) says which file names rest on this.

## The disc check

`VolumeCheck` compares the disc with a record in the executable: the number of files, the number of folders and the sum of the file sizes. The record follows
the marker `$D!f8q#$`. It was written into the finished executable for each disc, so the source leaves it filled with FF. 1.03 has room for three discs, and the
US version uses all of them. 1.06 checks only that the disc holds more than 665,600 bytes.

| Disc | Versions | Files | Folders | Bytes |
|---|---|---:|---:|---:|
| US | 1.02, 1.03 | 1,163 | 33 | 714,302,118 |
| US, second record | 1.03 | 455 | 9 | 716,523,428 |
| US, third record | 1.03 | 531 | 12 | 715,290,907 |
| German | 1.02, 1.03 | 474 | 13 | 715,891,473 |
| French | 1.03 | 458 | 9 | 714,299,605 |
| Italian | 1.02, 1.03 | 456 | 9 | 716,015,448 |
| Spanish | 1.02, 1.03 | 455 | 9 | 717,118,232 |

Executables of one version for different languages differ only in this record.
