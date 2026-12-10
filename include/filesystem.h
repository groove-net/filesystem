#ifndef FILESYSTEM_H
#define FILESYSTEM_H

/* Path utilities - POSIX only (opendir/readdir/stat/mkdir/unlink/getcwd). */

#include "strtoolkit.h"

#include <dirent.h>
#include <stddef.h>
#include <stdint.h>

/* Remove trailing '/' characters from a path buffer in place.
 *
 * p - path to modify. The root "/" is preserved: a length of 1 is never
 *     stripped below itself. The result stays NUL-terminated.
 */
void FileSystem_strip_trailing(InlineString4096* p);

/* Join two path segments with a single '/' separator.
 *
 * out  - destination buffer, cleared before writing.
 * base - left path segment (may be empty).
 * sub  - right path segment (may be empty).
 *
 * Returns 1 on success, 0 if any argument is NULL or the result does not
 * fit in out.
 */
int FileSystem_join(InlineString4096* out, const char* base, const char* sub);

/* Extract the final path component.
 *
 * path - input path.
 * out  - receives the filename (empty for a path ending in '/').
 *
 * Returns 1 on success, 0 if an argument is NULL or the name does not fit.
 */
int FileSystem_filename(const InlineString4096* path, InlineString64* out);

/* Extract the parent directory of a path.
 *
 * path - input path.
 * out  - receives the directory part. The root "/" maps to "/", and a
 *        relative name with no directory maps to ".".
 *
 * Returns 1 on success, 0 if an argument is NULL or the result overflows.
 */
int FileSystem_dirname(const InlineString4096* path, InlineString4096* out);

/* Extract the filename without its final extension.
 *
 * path - input path.
 * out  - receives the stem. Only the last extension is removed, and a
 *        leading dot (e.g. ".bashrc") is not treated as an extension.
 *
 * Returns 1 on success, 0 if an argument is NULL or the stem does not fit.
 */
int FileSystem_stem(const InlineString4096* path, InlineString64* out);

/* Test whether the final path component ends with an extension.
 *
 * path - input path.
 * ext  - extension including the leading dot (e.g. ".monosys").
 *
 * Returns 1 if the filename ends with ext, 0 otherwise or on NULL input.
 */
int FileSystem_has_extension(const InlineString4096* path, const char* ext);

/* Test whether a path is absolute.
 *
 * Returns 1 if path begins with '/', 0 otherwise or on NULL.
 */
int FileSystem_is_absolute(const char* path);

/* Store the current working directory.
 *
 * out - receives the directory. Cleared on failure.
 *
 * Returns 1 on success, 0 on failure or NULL.
 */
int FileSystem_cwd(InlineString4096* out);

/* Resolve a path to an absolute form.
 *
 * path - input path.
 * out  - receives the absolute path. The path is not normalized, so "."
 *        and ".." components are preserved.
 *
 * Returns 1 on success, 0 on NULL input, getcwd failure, or overflow.
 */
int FileSystem_absolute(const char* path, InlineString4096* out);

/* Test whether a path exists.
 *
 * Returns 1 if stat(path) succeeds, 0 otherwise or on NULL.
 */
int FileSystem_exists(const char* path);

/* Test whether a path is an existing directory.
 *
 * Returns 1 if the path exists and is a directory, 0 otherwise or on NULL.
 */
int FileSystem_is_dir(const char* path);

/* Remove a file with unlink.
 *
 * Returns 1 on success, 0 on failure or NULL. Does not remove directories.
 */
int FileSystem_remove(const char* path);

/* Read an entire file into a fixed buffer.
 *
 * path    - file to read.
 * out     - destination buffer (at least cap bytes).
 * cap     - maximum number of bytes to read (excluding any NUL).
 * out_len - receives the number of bytes read; set to 0 on failure.
 *
 * Returns 1 if the file is at most cap bytes and was fully read, 0 on
 * open/read error, a file larger than cap, or NULL arguments.
 *
 * If fewer than cap bytes are read, a NUL terminator is written at
 * out[*out_len]. If exactly cap bytes are read, no NUL is written and the
 * caller must provide cap + 1 writable bytes and terminate it themselves.
 */
int FileSystem_read_file(
    const char* path, char* out, size_t cap, size_t* out_len
);

/* Write len bytes to a file, creating or truncating it (0644).
 *
 * path - file to write.
 * data - bytes to write (may be NULL only when len is 0).
 * len  - number of bytes to write.
 *
 * Returns 1 on success, 0 on NULL input, open failure, or short write.
 */
int FileSystem_write_file(const char* path, const char* data, size_t len);

/* Create a directory and any missing parent directories (0755).
 *
 * path - directory path to create.
 *
 * Returns 1 if the directory exists afterward (already present or created),
 * 0 on NULL/empty path, creation failure, or an existing non-directory
 * component.
 */
int FileSystem_mkdir_p(const char* path);

/* Open a directory for iteration.
 *
 * path - directory to open.
 *
 * Returns an opaque directory handle used by FileSystem_read_dir and
 * FileSystem_close_dir, or NULL if the directory cannot be opened. The
 * handle must be released with FileSystem_close_dir when iteration is done.
 */
DIR* FileSystem_open_dir(const char* path);

/* Read the next entry from a directory opened with FileSystem_open_dir.
 *
 * d - directory handle from FileSystem_open_dir.
 *
 * Entries "." and ".." are skipped. The returned name points into internal
 * storage and is valid only until the next call to FileSystem_read_dir on
 * the same handle, or until FileSystem_close_dir. Entry order is not
 * guaranteed.
 *
 * Returns the next entry name, or NULL when there are no more entries.
 */
const char* FileSystem_read_dir(DIR* d);

/* Release a directory handle returned by FileSystem_open_dir.
 *
 * d - directory handle to close. No-op on NULL. After this call the handle
 *     and any name returned by FileSystem_read_dir are no longer valid.
 */
void FileSystem_close_dir(DIR* d);

#endif
