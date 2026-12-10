#include "filesystem.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define FS_CHECK(expr)                                                         \
    do {                                                                       \
        if ((expr) != STRING_OK)                                               \
            return 0;                                                          \
    } while (0)

void FileSystem_strip_trailing(InlineString4096* p)
{
    if (!p)
        return;
    while (p->len > 1 && p->data[p->len - 1] == '/')
        p->len--;
    p->data[p->len] = '\0';
}

int FileSystem_join(InlineString4096* out, const char* base, const char* sub)
{
    if (!out || !base || !sub)
        return 0;

    inline_str_clear(*out);
    if (base[0] != '\0') {
        FS_CHECK(inline_str_append_c(*out, base));
        if (out->data[out->len - 1] != '/' && sub[0] != '\0')
            FS_CHECK(inline_str_append_ch(*out, '/'));
    }
    FS_CHECK(inline_str_append_c(*out, sub));
    return 1;
}

int FileSystem_filename(const InlineString4096* path, InlineString64* out)
{
    const char* name;
    size_t i;

    if (!path || !out)
        return 0;

    name = path->data;
    for (i = 0; i < path->len; i++) {
        if (path->data[i] == '/')
            name = path->data + i + 1;
    }
    FS_CHECK(inline_str_assign_c(*out, name));
    return 1;
}

int FileSystem_dirname(const InlineString4096* path, InlineString4096* out)
{
    size_t i;

    if (!path || !out)
        return 0;

    i = path->len;
    while (i > 1 && path->data[i - 1] == '/')
        i--;
    while (i > 0 && path->data[i - 1] != '/')
        i--;
    while (i > 1 && path->data[i - 1] == '/')
        i--;

    inline_str_clear(*out);
    if (i == 0)
        FS_CHECK(inline_str_assign_c(*out, "."));
    else
        FS_CHECK(inline_str_append_range(*out, path->data, i));
    return 1;
}

int FileSystem_stem(const InlineString4096* path, InlineString64* out)
{
    size_t name_start = 0;
    size_t dot = 0;
    int has_dot = 0;
    size_t i;
    size_t len;

    if (!path || !out)
        return 0;

    for (i = 0; i < path->len; i++) {
        if (path->data[i] == '/')
            name_start = i + 1;
    }
    for (i = name_start + 1; i < path->len; i++) {
        if (path->data[i] == '.') {
            dot = i;
            has_dot = 1;
        }
    }

    len = has_dot ? dot - name_start : path->len - name_start;
    FS_CHECK(inline_str_assign_range(*out, path->data + name_start, len));
    return 1;
}

int FileSystem_has_extension(const InlineString4096* path, const char* ext)
{
    size_t name_start = 0;
    size_t dot = 0;
    int has_dot = 0;
    size_t i;
    size_t ext_len;

    if (!path || !ext)
        return 0;

    ext_len = strlen(ext);
    for (i = 0; i < path->len; i++) {
        if (path->data[i] == '/')
            name_start = i + 1;
    }
    for (i = name_start + 1; i < path->len; i++) {
        if (path->data[i] == '.') {
            dot = i;
            has_dot = 1;
        }
    }

    if (!has_dot)
        return 0;
    return path->len - dot == ext_len &&
           strncmp(path->data + dot, ext, ext_len) == 0;
}

int FileSystem_is_absolute(const char* path)
{
    return path != NULL && path[0] == '/';
}

int FileSystem_cwd(InlineString4096* out)
{
    if (!out)
        return 0;
    if (!getcwd(out->data, sizeof(out->data))) {
        inline_str_clear(*out);
        return 0;
    }
    out->len = strlen(out->data);
    return 1;
}

int FileSystem_absolute(const char* path, InlineString4096* out)
{
    InlineString4096 cwd;

    if (!path || !out)
        return 0;

    if (FileSystem_is_absolute(path)) {
        FS_CHECK(inline_str_assign_c(*out, path));
        return 1;
    }
    if (!FileSystem_cwd(&cwd))
        return 0;
    return FileSystem_join(out, cwd.data, path);
}

int FileSystem_exists(const char* path)
{
    struct stat st;
    if (!path)
        return 0;
    return stat(path, &st) == 0;
}

int FileSystem_is_dir(const char* path)
{
    struct stat st;
    if (!path)
        return 0;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

int FileSystem_remove(const char* path)
{
    if (!path)
        return 0;
    return unlink(path) == 0;
}

int FileSystem_read_file(const char* path, char* out, size_t cap, size_t* out_len)
{
    int fd;
    size_t total = 0;
    char probe;
    ssize_t n;

    if (!path || !out || !out_len || cap == 0) {
        if (out_len)
            *out_len = 0;
        return 0;
    }

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        *out_len = 0;
        return 0;
    }

    while (total < cap) {
        n = read(fd, out + total, cap - total);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            close(fd);
            *out_len = 0;
            return 0;
        }
        if (n == 0)
            break;
        total += (size_t)n;
    }

    /* Detect files larger than the buffer. */
    n = read(fd, &probe, 1);
    close(fd);
    if (n < 0) {
        *out_len = 0;
        return 0;
    }
    if (n > 0) {
        *out_len = 0;
        return 0;
    }

    if (total < cap)
        out[total] = '\0';
    *out_len = total;
    return 1;
}

int FileSystem_write_file(const char* path, const char* data, size_t len)
{
    int fd;
    size_t off = 0;

    if (!path || (!data && len > 0))
        return 0;

    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        return 0;

    while (off < len) {
        ssize_t n = write(fd, data + off, len - off);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            close(fd);
            return 0;
        }
        if (n == 0) {
            close(fd);
            return 0;
        }
        off += (size_t)n;
    }

    close(fd);
    return 1;
}

int FileSystem_mkdir_p(const char* path)
{
    InlineString4096 cur;
    const char* p;

    if (!path || path[0] == '\0')
        return 0;
    if (FileSystem_is_dir(path))
        return 1;

    p = path;
    inline_str_clear(cur);
    if (*p == '/') {
        FS_CHECK(inline_str_append_ch(cur, '/'));
        p++;
    }

    while (*p) {
        const char* slash = strchr(p, '/');
        size_t part_len = slash ? (size_t)(slash - p) : strlen(p);

        if (part_len > 0) {
            if (cur.len > 0 && cur.data[cur.len - 1] != '/')
                FS_CHECK(inline_str_append_ch(cur, '/'));
            FS_CHECK(inline_str_append_range(cur, p, part_len));

            if (mkdir(cur.data, 0755) != 0) {
                if (errno == EEXIST) {
                    if (!FileSystem_is_dir(cur.data))
                        return 0;
                } else {
                    return 0;
                }
            }
        }
        if (!slash)
            break;
        p = slash + 1;
    }
    return 1;
}

DIR* FileSystem_open_dir(const char* path)
{
    return opendir(path);
}

const char* FileSystem_read_dir(DIR* d)
{
    for (;;) {
        struct dirent* de = readdir(d);
        if (!de)
            return NULL;
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;
        return de->d_name;
    }
}

void FileSystem_close_dir(DIR* d)
{
    if (d)
        closedir(d);
}
