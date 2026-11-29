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
| 13 | uint8 | Width of the offset field. Every archive this format describes uses `4` |
| 14 | uint32 | Absolute offset of the file's first byte |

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

- It does not decompress. The public description of this container says it is
  stored uncompressed. A width byte other than 4 is an error, not a guess.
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
