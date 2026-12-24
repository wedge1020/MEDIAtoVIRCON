/* The table of input formats, and the ways of choosing one: by name (-f, or the
 * program's own name), by content (magic numbers) and by file extension.
 * Only formats listed here are ever handed to the libraries, always with the
 * decoder named: neither library gets to guess (and so cannot be talked into
 * running a script or playlist format disguised as a picture or a sound). */
#include <ctype.h>
#include <string.h>
#include "MEDIAtoVIRCON.h"

const media_format formats[] = {
    { "png",  "",                  KIND_IMAGE, "png",   "Portable Network Graphics" },
    { "jpeg", "jpg jpe jfif",      KIND_IMAGE, "mjpeg", "JPEG" },
    { "gif",  "",                  KIND_IMAGE, "gif",   "GIF (first frame, or --frame)" },
    { "bmp",  "dib",               KIND_IMAGE, "bmp",   "Windows bitmap" },
    { "tiff", "tif",               KIND_IMAGE, "tiff",  "TIFF (first page)" },
    { "webp", "",                  KIND_IMAGE, "webp",  "WebP (animated: FFmpeg 9.0+)" },
    { "tga",  "targa",             KIND_IMAGE, "targa", "Truevision Targa" },
    { "pnm",  "ppm pgm pbm pam",   KIND_IMAGE, "pnm",   "Netpbm (PBM, PGM, PPM, PAM)" },
    { "pcx",  "",                  KIND_IMAGE, "pcx",   "ZSoft PCX" },
    { "ico",  "",                  KIND_IMAGE, "ico",   "Windows icon (--frame picks one)" },
    { "xpm",  "",                  KIND_IMAGE, "xpm",   "X pixmap" },
    { "wav",  "wave",              KIND_SOUND, "wav",  "RIFF WAVE" },
    { "mp3",  "",                  KIND_SOUND, "mp3",  "MPEG audio layer III" },
    { "ogg",  "oga opus",          KIND_SOUND, "ogg",  "Ogg (Vorbis, Opus, FLAC)" },
    { "flac", "",                  KIND_SOUND, "flac", "FLAC" },
    { "aiff", "aif aifc",          KIND_SOUND, "aiff", "Audio IFF" },
    { "au",   "snd",               KIND_SOUND, "au",   "Sun/NeXT audio" },
    { "m4a",  "mp4 m4b mov",       KIND_SOUND, "mov",  "MPEG-4 audio (AAC, ALAC)" },
    { "aac",  "adts",              KIND_SOUND, "aac",  "raw AAC (ADTS)" },
    { "wma",  "asf",               KIND_SOUND, "asf",  "Windows Media Audio" },
    { "voc",  "",                  KIND_SOUND, "voc",  "Creative Voice" },
    { "mid",  "midi smf",          KIND_MUSIC, "",     "Standard MIDI File" },
    { "tone", "",                  KIND_MUSIC, "",     "V32SYNTH tone file" },
    { "tmx",  "",                  KIND_MAP,   "",     "Tiled map" },
};
const size_t nformats = sizeof formats / sizeof formats[0];

static int ieq(const char *a, const char *b, size_t blen)
{
    size_t i;
    for (i = 0; i < blen; i++)
        if (!a[i] || tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return 0;
    return a[i] == '\0';
}

const media_format *format_by_name(const char *name)
{
    for (size_t i = 0; i < nformats; i++) {
        const char *p = formats[i].aliases;
        if (ieq(name, formats[i].name, strlen(formats[i].name))) return &formats[i];
        while (*p) {
            size_t len = strcspn(p, " ");
            if (ieq(name, p, len)) return &formats[i];
            p += len;
            while (*p == ' ') p++;
        }
    }
    return NULL;
}

static const char *base_name(const char *path)
{
    const char *b = path;
    for (const char *p = path; *p; p++)
        if (*p == '/'
#ifdef _WIN32
            || *p == '\\' || *p == ':'
#endif
           ) b = p + 1;
    return b;
}

const media_format *format_by_extension(const char *path)
{
    const char *dot = strrchr(base_name(path), '.');
    return dot && dot[1] ? format_by_name(dot + 1) : NULL;
}

/* "JPEGtoVTEX", "WAVtoVSND.exe", "MIDtoTONE", "TMXtoVMAP" ... -> that format (any letter case),
 * and for music what it becomes (*to; may be NULL).  The ending must suit the
 * format: "WAVtoVTEX", "TONEtoTONE", "MEDIAtoVIRCON" and the rest -> NULL (autodetect). */
const media_format *format_by_program(const char *argv0, music_target *to)
{
    static const char *const suffix[] = { "toVTEX", "toVSND", "toVSND", "toTONE", "toWAV", "toMP3", "toVMAP" };
    static const media_kind kind[] = { KIND_IMAGE, KIND_SOUND, KIND_MUSIC, KIND_MUSIC, KIND_MUSIC, KIND_MUSIC, KIND_MAP };
    static const music_target target[] = { TO_DEFAULT, TO_DEFAULT, TO_VSND, TO_TONE, TO_WAV, TO_MP3, TO_DEFAULT };
    char base[64];
    size_t len;
    snprintf(base, sizeof base, "%s", base_name(argv0));
    len = strlen(base);
    if (len > 4 && ieq(base + len - 4, ".exe", 4)) base[len -= 4] = '\0';
    for (int i = 0; i < 7; i++) {
        size_t s = strlen(suffix[i]);
        if (len > s && ieq(base + len - s, suffix[i], s)) {
            char name[64];
            snprintf(name, sizeof name, "%.*s", (int)(len - s), base);
            const media_format *f = format_by_name(name);
            if (!f || f->kind != kind[i]) continue;
            if (target[i] == TO_TONE && strcmp(f->name, "mid")) continue;   /* only MIDI becomes .tone */
            if (to) *to = target[i];
            return f;
        }
    }
    return NULL;
}

#define HAS(off, str) (n >= (off) + sizeof(str) - 1 && !memcmp(d + (off), str, sizeof(str) - 1))

const media_format *format_by_content(const unsigned char *d, size_t n)
{
    const char *f = NULL;
    if      (HAS(0, "\x89PNG\r\n\x1a\n"))                    f = "png";
    else if (HAS(0, "\xff\xd8\xff"))                         f = "jpeg";
    else if (HAS(0, "GIF87a") || HAS(0, "GIF89a"))           f = "gif";
    else if (HAS(0, "II*\0") || HAS(0, "MM\0*"))             f = "tiff";
    else if (HAS(0, "RIFF") && HAS(8, "WEBP"))               f = "webp";
    else if (HAS(0, "RIFF") && HAS(8, "WAVE"))               f = "wav";
    else if (HAS(0, "OggS"))                                 f = "ogg";
    else if (HAS(0, "fLaC"))                                 f = "flac";
    else if (HAS(0, "FORM") && (HAS(8, "AIFF") || HAS(8, "AIFC"))) f = "aiff";
    else if (HAS(0, ".snd"))                                 f = "au";
    else if (HAS(4, "ftyp"))                                 f = "m4a";
    else if (HAS(0, "\x30\x26\xb2\x75\x8e\x66\xcf\x11"))     f = "wma";
    else if (HAS(0, "Creative Voice File\x1a"))              f = "voc";
    else if (HAS(0, "MThd") && HAS(4, "\0\0\0"))              f = "mid";
    else if (HAS(0, "/* XPM */"))                            f = "xpm";
    else if (HAS(0, "\0\0\1\0"))                             f = "ico";
    else if (HAS(0, "BM") && HAS(6, "\0\0\0\0"))             f = "bmp";
    else if (n > 2 && d[0] == 'P' && d[1] >= '1' && d[1] <= '7' && isspace(d[2])) f = "pnm";
    else if (HAS(0, "ID3"))                                  f = "mp3";
    else if (n > 1 && d[0] == 0xff && (d[1] & 0xf6) == 0xf0) f = "aac";
    else if (n > 2 && d[0] == 0xff && (d[1] & 0xe0) == 0xe0 && (d[1] & 0x06) == 0x02
             && (d[2] & 0xf0) != 0xf0)                       f = "mp3";
    return f ? format_by_name(f) : NULL;
}
