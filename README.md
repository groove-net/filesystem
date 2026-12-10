# filesystem

POSIX path utilities for C (join, dirname, basename, cwd, absolute paths),
extracted from the `monosys` project.

`strtoolkit` is vendored in (`include/strtoolkit.h`, `src/strtoolkit.c`)
because this module builds on its inline-string helpers, so the library is
self-contained.

- `include/filesystem.h` — public header
- `src/filesystem.c` — implementation

Build the static library with `make` (outputs `lib/libfilesystem.a`).
