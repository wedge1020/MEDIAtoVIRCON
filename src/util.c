/* Messages, UTF-8 file names and writing the output files. */
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <libavutil/error.h>
#include "MEDIAtoVIRCON.h"
#ifdef _WIN32
#include <windows.h>
#endif

static void vmsg(const char *what, const char *fmt, va_list ap)
{
    fprintf(stderr, PROGNAME ": %s: ", what);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
}

void diag(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); vmsg("error", fmt, ap); va_end(ap);
}

void warning(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); vmsg("warning", fmt, ap); va_end(ap);
}

void av_fail(const char *doing, const char *path, int err)
{
    char text[AV_ERROR_MAX_STRING_SIZE];
    av_strerror(err, text, sizeof text);
    diag("cannot %s \"%s\": %s", doing, path, text);
}

FILE *open_utf8(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t wpath[32768], wmode[8];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, 32768) ||
        !MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 8)) { errno = EINVAL; return NULL; }
    return _wfopen(wpath, wmode);
#else
    return fopen(path, mode);
#endif
}

int same_file(const char *a, const char *b)
{
    if (!strcmp(a, b)) return 1;
#ifndef _WIN32
    struct stat sa, sb;
    if (!stat(a, &sa) && !stat(b, &sb))
        return sa.st_dev == sb.st_dev && sa.st_ino == sb.st_ino;
#endif
    return 0;
}

int is_folder(const char *path)
{
#ifdef _WIN32
    wchar_t wpath[32768];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, 32768)) return 0;
    DWORD a = GetFileAttributesW(wpath);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat s;
    return !stat(path, &s) && S_ISDIR(s.st_mode);
#endif
}

static int put32(FILE *f, uint32_t v)      /* the formats are little-endian */
{
    unsigned char b[4] = { v & 255, (v >> 8) & 255, (v >> 16) & 255, v >> 24 };
    return fwrite(b, 1, 4, f) == 4;
}

/* 8-byte signature, 32-bit header fields, then the data (already in file order) */
int write_output(const char *path, const char *signature,
                 const uint32_t *fields, size_t nfields,
                 const void *data, size_t size)
{
    FILE *f = open_utf8(path, "wb");
    if (!f) { diag("cannot open output file \"%s\": %s", path, strerror(errno)); return 1; }
    int ok = fwrite(signature, 1, 8, f) == 8;
    for (size_t i = 0; ok && i < nfields; i++) ok = put32(f, fields[i]);
    ok = ok && fwrite(data, 1, size, f) == size;
    if (fclose(f)) ok = 0;
    if (!ok) { diag("cannot write \"%s\"", path); remove(path); return 1; }
    return 0;
}
