# filesystem

POSIX path utilities for C (join, dirname, basename, cwd, absolute paths),
extracted from the `monosys` project.

This module builds on `strtoolkit`'s inline-string helpers, declared as a
dependency in `excalibur.txt`. `make` runs `excalibur install`, which fetches
and builds `strtoolkit`, placing its header in `include/` and its archive in
`lib/`. When consumed as a dependency, `strtoolkit`'s include dir is provided
transitively by excalibur.

- `include/filesystem.h` — public header
- `src/filesystem.c` — implementation

Build the static library with `make` (outputs `lib/libfilesystem.a`).
