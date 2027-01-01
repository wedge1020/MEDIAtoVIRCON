/* MEDIAtoVIRCON: convert images to Vircon32 textures (VTEX), sounds to
 * Vircon32 sounds (VSND), MIDI files to V32SYNTH tone files (.tone), and
 * Tiled maps (.tmx) to tile map files (.vmap).
 * Shared declarations. */
#ifndef MEDIATOVIRCON_H
#define MEDIATOVIRCON_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define  VERSION  "20270101-release"

#define PROGNAME           "MEDIAtoVIRCON"
#define V32_TEXTURE_SIDE   1024                   /* largest texture width/height */
#define V32_MAX_SAMPLES    (256u * 1024 * 1024)   /* all sounds of one cartridge  */
#define V32_BIOS_SAMPLES   (1024u * 1024)         /* the BIOS sound               */
#define V32_NATIVE_RATE    44100

typedef enum { KIND_IMAGE, KIND_SOUND, KIND_MUSIC, KIND_MAP } media_kind;

/* what a music input (MIDI, .tone) becomes */
typedef enum { TO_DEFAULT, TO_TONE, TO_VSND, TO_WAV, TO_MP3 } music_target;

enum { PEAK_DEFAULT, PEAK_OFF, PEAK_AT };

#define MP3_FADE   8.0           /* seconds a looping song fades out over, in an MP3 */
#define MP3_PEAK  (-1.0)         /* dBFS an MP3's loudest sample is brought to       */

typedef struct {
    const char *name;     /* canonical name, as given to -f                      */
    const char *aliases;  /* space separated: other names and file extensions    */
    media_kind  kind;
    const char *decoder;  /* FFmpeg decoder (images) or demuxer (sounds, GIF, ICO);
                             "" for music and maps, which FFmpeg never sees    */
    const char *desc;
} media_format;

typedef struct {
    int         verbose;
    int         rate;            /* output sample rate; 0 = keep the input's     */
    int         width, height;   /* -s WxH; 0 = keep the input's                 */
    int         fit;             /* --fit: shrink to fit within a texture        */
    int         point;           /* --filter point (else lanczos)                */
    int         bios;            /* --bios: apply the BIOS sound limit          */
    long        frame;           /* --frame: which image of a multi-image file   */
    int         grid;            /* --grid: MIDI notes snap to 1/grid notes      */
    int         voices;          /* --voices: most notes a MIDI file plays at once */
    int         loops;           /* --loops: passes of a looping song in a sound */
    const char *song;            /* --song: which song of a .tone file; NULL: the first */
    double      fade;            /* --fade: seconds; below 0: the output's default */
    int         peak_set;        /* --peak: PEAK_DEFAULT, PEAK_OFF or PEAK_AT    */
    double      peak;            /* --peak: dBFS, with PEAK_AT                   */
    const char *title;           /* --title: of an MP3; NULL: the song's name    */
    const char *layer;           /* --layer: the one layer of a map; NULL: all   */
} options;

/* formats.c */
extern const media_format formats[];
extern const size_t       nformats;
const media_format *format_by_name(const char *name);
const media_format *format_by_extension(const char *path);
const media_format *format_by_content(const unsigned char *d, size_t n);
const media_format *format_by_program(const char *argv0, music_target *to);

/* util.c */
void  diag(const char *fmt, ...);                       /* "MEDIAtoVIRCON: error: ..." */
void  warning(const char *fmt, ...);
void  av_fail(const char *doing, const char *path, int err);
FILE *open_utf8(const char *path, const char *mode);
int   same_file(const char *a, const char *b);
int   is_folder(const char *path);
int   write_output(const char *path, const char *signature,
                   const uint32_t *fields, size_t nfields,
                   const void *data, size_t size);

/* image.c, sound.c: both return 0 on success, having printed any error */
int  convert_image(const char *in, const char *out, const media_format *f, const options *o);
int  convert_sound(const char *in, const char *out, const media_format *f, const options *o);
void sound_library_version(char *buf, size_t n);

/* mp3.c: n pairs of 16-bit samples -> an MP3; returns 0 on success, errors printed */
int write_mp3(const char *out, const int16_t *s, long n, const char *title);

/* tone.c: MIDI -> .tone, and .tone or MIDI -> .vsnd, .wav or .mp3 (to says which) */
int          convert_music(const char *in, const char *out, music_target to,
                           const media_format *f, const options *o);
music_target music_target_of(const char *path);
const char  *music_target_extension(music_target t);

/* map.c: .tmx -> .vmap, one file per tile layer; out: NULL, a folder or a .vmap file */
int convert_map(const char *in, const char *out, const options *o);

#endif
