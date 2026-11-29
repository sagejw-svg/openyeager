# EALIB archives

Chuck Yeager's Air Combat (DOS, 1991) stores its assets in Electronic Arts LIB
archives. The layout below is the one this loader implements. It comes from the
public description of that container, chiefly the ModdingWiki page
"LIB Format (Electronic Arts)" (reverse engineered by TheAlmightyGuru), which
lists this game among the titles that use it.

This was not checked against a real DOS v1.0 archive in this environment. The
original files are copyrighted, they are not in the repository, and they must
not be committed. The tests build synthetic archives with `writeLib` and read
them back. When a real folder is pointed at with `--data`, a hash mismatch or
a parse error is reported instead of being papered over.

## Layout

Little-endian. No compression and no encryption in the form used here.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0 | 5 bytes | ASCII signature `EALIB` |
| 5 | uint16 | File count. This count does **not** include the terminator entry |
| 7 | entries | `file count + 1` directory entries |

Each directory entry is 18 bytes:

| Offset | Type | Meaning |
| --- | --- | --- |
| 0 | 13 bytes | 8.3 name, null padded. The real name ends at the first 0 byte |
| 13 | uint8 | Encoding flag. `0` raw, `1` LZSS, `3` a picture container |
| 14 | uint32 | Absolute offset of the file's first byte |

An early public note guessed that byte 13 was the width of the offset and was always 4. The layout that matches this game uses it as the encoding flag, and the offset is always a 32-bit little-endian integer. A flag other than 0, 1, or 3 is rejected. The empty terminator may carry any flag; it is not a file.

### LZSS (flag 1)

The stored bytes are a little-endian `uint32` declared length, then a bit stream.

- Window of 4096 bytes, filled with `0x20` before the first output byte.
- The window cursor starts at `0x0FEE`.
- Control bits are read least-significant-bit first. A set bit is a literal byte. A clear bit is a two-byte back-reference: 12-bit window offset, then a 4-bit length stored as `length - 3` (so copies are 3 to 18 bytes).
- `.FMD`, `.FME`, and `scenario.bin` are stored this way. `.PNT` members are raw.

### Picture containers (flag 3)

Flag 3 marks a self-describing picture. This build lists those entries and does not decode them.

The extra entry after the counted files has an empty name. Its offset is the
length of the archive. A file's size is the next entry's offset minus its own,
so the terminator is what sizes the last file.

```
size = 7 + (fileCount + 1) * 18 + sum(file sizes)
first data byte = 7 + (fileCount + 1) * 18
```

Names accepted by this loader are 1 to 12 printable ASCII characters and must
not contain `/`, `\`, or `:`. That keeps an extract from writing outside the
destination directory. A real archive that breaks the rule is rejected with
an error.

## What the loader does not do

- It does decompress flag 1. Flag 3 is recognized and left undecoded. Any other
  flag is an error, not a guess.
- It does not interpret the files inside. Images, models, sounds, flight
  tables, and missions are later milestones. `open-yeager-unlib list` prints
  names and sizes so those formats can be surveyed from a local install.
- It does not execute `YEAGER.EXE`. The executable is only sized and hashed
  so the folder can be identified.

## DOS v1.0 identification

The scanner compares `YEAGER.EXE`, `1A.LIB`, `1B.LIB`, `2A.LIB`, `2B.LIB`,
`3A.LIB`, and `4A.LIB` (any letter case) to sizes and SHA-256 values that have
been published for the DOS 1.0 set. Those hashes identify a folder. They are
not the files, and a mismatch does not stop a well-formed EALIB from being
listed.

Search order for `--data`:

1. The directory you passed.
2. If that directory does not itself hold the install, one level of
   subdirectories, skipping `build`, `src`, `data`, and `.git`.

## Tools

```
open-yeager-unlib list plane.lib
open-yeager-unlib extract plane.lib ./extract
open-yeager-unlib scan /path/to/dos/install
```

`extract` writes into a directory you name. Do not point it at the git tree
and do not commit the result. `./game/` and `*.lib` are gitignored for this
reason.
