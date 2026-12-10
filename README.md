# filesystem

POSIX path utilities for C (join, dirname, basename, cwd, absolute paths),
extracted from the `monosys` project.

This module builds on `strtoolkit`'s inline-string helpers, declared as a
dependency in `excalibur.txt`. `make` runs `excalibur install`, which fetches
and builds `strtoolkit`, placing its archive in `lib/`. The `strtoolkit.h`
header is included in `include/` so the module compiles standalone and when
consumed as an excalibur dependency.

- `include/filesystem.h` — public header
- `include/strtoolkit.h` — dependency header (for compilation)
- `src/filesystem.c` — implementation

Build the static library with `make` (outputs `lib/libfilesystem.a`).
