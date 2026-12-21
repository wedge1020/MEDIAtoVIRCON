/* Music: MIDI files and V32SYNTH tone files (.tone).
 *
 * A MIDI file becomes a .tone file: instruments and one looping song, notes
 * quantized to a grid, for the V32SYNTH player of v32lua, v32cc, v32c++,
 * V32BASIC and v32as to play in the game.  A .tone file (or a MIDI file) can
 * also be played through the same voice model into a sound: .vsnd or .wav (a
 * preview, or a recorded track for a game that does not use the player), or
 * .mp3 (to listen to outside the game).
 * The work is done by src/v32synth.c, the V32SYNTH core the compilers share. */
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "MEDIAtoVIRCON.h"
#include "v32synth.h"

#define MAX_INPUT (16L * 1024 * 1024)      /* larger than any MIDI or .tone file */

const char *music_target_extension(music_target t)
{
    return t == TO_TONE ? ".tone" : t == TO_WAV ? ".wav" : t == TO_MP3 ? ".mp3" : ".vsnd";
}

/* what an output name asks for, by its extension; TO_DEFAULT if it says nothing */
music_target music_target_of(const char *path)
{
    const char *dot = strrchr(path, '.');
    if (!dot || strpbrk(dot, "/\\")) return TO_DEFAULT;
    if (!strcmp(dot, ".tone") || !strcmp(dot, ".TONE")) return TO_TONE;
    if (!strcmp(dot, ".wav")  || !strcmp(dot, ".WAV"))  return TO_WAV;
    if (!strcmp(dot, ".vsnd") || !strcmp(dot, ".VSND")) return TO_VSND;
    if (!strcmp(dot, ".mp3")  || !strcmp(dot, ".MP3"))  return TO_MP3;
    return TO_DEFAULT;
}

/* the whole of a file, with a 0 after it; NULL (reported) on failure */
static char *slurp(FILE *f, const char *path, long *size)
{
    char *d = NULL;
    long n = 0, cap = 0;
    for (;;) {
        if (n + 4096 + 1 > cap) {
            cap = cap ? cap * 2 : 65536;
            char *g = realloc(d, (size_t)cap);
            if (!g) { diag("out of memory"); free(d); return NULL; }
            d = g;
        }
        size_t got = fread(d + n, 1, 4096, f);
        n += (long)got;
        if (n > MAX_INPUT) { diag("\"%s\" is too large for a music file", path); free(d); return NULL; }
        if (got < 4096) break;
    }
    if (ferror(f)) { diag("cannot read \"%s\"", path); free(d); return NULL; }
    d[n] = '\0';
    *size = n;
    return d;
}

static char *read_input(const char *path, long *size)
{
    FILE *f = open_utf8(path, "rb");
    if (!f) { diag("cannot open input file \"%s\": %s", path, strerror(errno)); return NULL; }
    char *d = slurp(f, path, size);
    fclose(f);
    return d;
}

/* MIDI -> .tone text, written to the output file */
static int midi_to_tone_file(const unsigned char *d, long n, const char *in, const char *out, const options *o)
{
    char err[512];
    FILE *f = open_utf8(out, "w");
    if (!f) { diag("cannot open output file \"%s\": %s", out, strerror(errno)); return 1; }
    int ok = v32s_midi_data_to_tone(d, n, in, f, o->grid, o->voices, err, sizeof err);
    if (fclose(f)) ok = 0;
    if (!ok) {
        if (err[0]) diag("%s", err); else diag("cannot write \"%s\"", out);
        remove(out);
        return 1;
    }
    if (o->verbose) printf("wrote \"%s\"\n", out);
    return 0;
}

/* MIDI -> .tone text in memory (through a temporary file) */
static char *midi_to_tone_text(const unsigned char *d, long n, const char *in, const options *o)
{
    char err[512];
    long size;
    FILE *t = tmpfile();
    if (!t) {
        diag("cannot make a temporary file (%s); convert \"%s\" to .tone first", strerror(errno), in);
        return NULL;
    }
    if (!v32s_midi_data_to_tone(d, n, in, t, o->grid, o->voices, err, sizeof err)) {
        diag("%s", err);
        fclose(t);
        return NULL;
    }
    rewind(t);
    char *text = slurp(t, in, &size);
    fclose(t);
    return text;
}

/* the song to play: --song, else the first song that is not a sound effect */
static int pick_song(const V32SDoc *doc, const char *in, const char *name)
{
    if (name) {
        int s = v32s_find_song(doc, name);
        if (s < 0) diag("\"%s\" has no song or sfx named '%s'", in, name);
        return s;
    }
    for (int s = 0; s < doc->nsongs; s++)
        if (!doc->songs[s].is_sfx) return s;
    if (doc->nsongs > 0) return 0;
    diag("\"%s\" has no songs", in);
    return -1;
}

static int16_t clip16(float x)       /* as the V32SYNTH core writes its sounds */
{
    float v = x * 32768.0f;
    if (v > 32767) v = 32767;
    if (v < -32768) v = -32768;
    return (int16_t)lrintf(v);
}

static void put16(unsigned char *b, int16_t v)
{
    b[0] = (uint16_t)v & 255;
    b[1] = (uint16_t)v >> 8;
}

/* bring the loudest sample to db dBFS */
static void set_peak(float *st, long n, double db)
{
    float most = 0;
    for (long i = 0; i < n * 2; i++)
        if (fabsf(st[i]) > most) most = fabsf(st[i]);
    if (most <= 0) return;                     /* silence stays silence */
    float gain = (float)(pow(10.0, db / 20.0) * (32767.0 / 32768.0)) / most;
    for (long i = 0; i < n * 2; i++) st[i] *= gain;
}

/* fade the last len sample pairs of st (n pairs long) down to silence */
static void fade_out(float *st, long n, long len)
{
    for (long i = 0; i < len; i++) {
        float g = (float)(len - 1 - i) / (float)len;
        st[2 * (n - len + i)] *= g;
        st[2 * (n - len + i) + 1] *= g;
    }
}

static int write_sound(const char *out, music_target to, const float *st, long n, const char *title)
{
    long count = n > 0 ? n : 1;
    if (to == TO_MP3) {
        int16_t *s = calloc((size_t)count, 4);
        if (!s) { diag("out of memory"); return 1; }
        for (long i = 0; i < n * 2; i++) s[i] = clip16(st[i]);
        int rc = write_mp3(out, s, count, title);
        free(s);
        return rc;
    }
    unsigned char *s = calloc((size_t)count, 4);
    if (!s) { diag("out of memory"); return 1; }
    for (long i = 0; i < n * 2; i++) put16(s + 2 * i, clip16(st[i]));
    int rc;
    if (to == TO_VSND) {
        uint32_t fields[1] = { (uint32_t)count };
        rc = write_output(out, "V32-VSND", fields, 1, s, (size_t)count * 4);
    } else {
        /* "RIFF" and the size make the 8-byte signature; then WAVE, fmt and data */
        unsigned char sig[8] = { 'R', 'I', 'F', 'F' };
        uint32_t riff = 36 + (uint32_t)count * 4;
        for (int i = 0; i < 4; i++) sig[4 + i] = (riff >> (8 * i)) & 255;
        uint32_t fields[9] = {
            0x45564157u, 0x20746d66u, 16,                 /* "WAVE" "fmt " size     */
            1u | 2u << 16, V32_NATIVE_RATE,               /* PCM, stereo; rate      */
            V32_NATIVE_RATE * 4, 4u | 16u << 16,          /* bytes/s; align, bits   */
            0x61746164u, (uint32_t)count * 4              /* "data" size            */
        };
        rc = write_output(out, (const char *)sig, fields, 9, s, (size_t)count * 4);
    }
    free(s);
    return rc;
}

int convert_music(const char *in, const char *out, music_target to, const media_format *f, const options *o)
{
    long n = 0;
    char *data = read_input(in, &n), *text = NULL;
    V32SDoc *doc = NULL;
    float *st = NULL;
    int rc = 1, midi = !strcmp(f->name, "mid");
    char err[512];

    if (!data) return 1;
    if (to == TO_TONE) {
        if (midi) rc = midi_to_tone_file((const unsigned char *)data, n, in, out, o);
        else diag("\"%s\" is already a tone file (it can become a .vsnd, a .wav or an .mp3)", in);
        goto done;
    }
    if (midi) {
        text = midi_to_tone_text((const unsigned char *)data, n, in, o);
        if (!text) goto done;
    } else {
        if (memchr(data, 0, (size_t)n)) { diag("\"%s\" is not a tone file (it is not text)", in); goto done; }
        text = data;
        data = NULL;
    }
    doc = v32s_parse_text(text, in, err, sizeof err);
    if (!doc) { diag("%s", err); goto done; }
    int song = pick_song(doc, in, o->song);
    if (song < 0) goto done;
    /* A fade goes on into the loop after the last pass: play enough further
     * passes to cover it, then cut.  A song that does not loop ends by itself. */
    const V32SSong *sg = &doc->songs[song];
    double seconds = o->fade >= 0 ? o->fade : to == TO_MP3 ? MP3_FADE : 0;
    long pass = 0, fade = 0;
    int extra = 0;
    for (int k = 0; k < sg->nch; k++)
        if (sg->ch[k].frames > pass) pass = sg->ch[k].frames;
    pass *= V32S_RATE / V32S_FPS;
    if (sg->loop && pass > 0) {
        fade = lround(seconds * V32S_RATE);
        extra = (int)((fade + pass - 1) / pass);
    }
    long loop_start;
    long samples = v32s_render(doc, song, o->loops + extra, &st, &loop_start);
    if (!st) { diag("out of memory"); goto done; }
    if (fade) {
        samples = pass * o->loops + fade;
        fade_out(st, samples, fade);
    }
    size_t limit = o->bios ? V32_BIOS_SAMPLES : V32_MAX_SAMPLES;
    if ((size_t)samples > limit) {
        diag("\"%s\": %s is longer than %s (%ld samples)", in, doc->songs[song].name,
             o->bios ? "a BIOS sound may be" : "a whole cartridge's sound memory", samples);
        goto done;
    }
    if (v32s_render_wraps > 0)
        warning("\"%s\": the mix went past 16 bits in %ld samples; the console wraps them (clicks): "
                "lower some instrument volumes", in, v32s_render_wraps);
    if (o->peak_set == PEAK_AT) set_peak(st, samples, o->peak);
    else if (o->peak_set == PEAK_DEFAULT && to == TO_MP3) set_peak(st, samples, MP3_PEAK);
    if (o->verbose)
        printf("%s %s, %d channel(s)%s -> %ld samples (%.2f s)\n", doc->songs[song].is_sfx ? "sfx" : "song",
               doc->songs[song].name, doc->songs[song].nch,
               doc->songs[song].loop ? ", loops (one pass per --loops)" : "", samples, (double)samples / V32S_RATE);
    rc = write_sound(out, to, st, samples, o->title ? o->title : doc->songs[song].name);
    if (!rc && o->verbose) printf("wrote \"%s\"\n", out);
done:
    free(st);
    v32s_free(doc);
    free(text);
    free(data);
    return rc;
}
