/* MEDIAtoVIRCON: Tiled maps (.tmx) to .vmap files, one for each tile layer: 32-bit
 * little-endian words with no header, as tiled2vircon writes them.  The map is read
 * by tmx.c, which the v32 tools share; FFmpeg takes no part. */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "MEDIAtoVIRCON.h"
#include "tmx.h"

/* the files this run has written: two maps in one folder must not overwrite each other */
static struct made { char *path; const char *from; } *made;
static size_t nmade;

static int vmap_name(const char *s)          /* does it end in .vmap, in any letter case? */
{
    size_t n = strlen(s);
    if (n < 5) return 0;
    for (int i = 0; i < 5; i++) if ((s[n - 5 + i] | (i ? 32 : 0)) != ".vmap"[i]) return 0;
    return 1;
}

static int write_words(const char *path, const unsigned *w, size_t n)
{
    FILE *f = open_utf8(path, "wb");
    if (!f) { diag("cannot open output file \"%s\": %s", path, strerror(errno)); return 1; }
    int ok = 1;
    for (size_t i = 0; ok && i < n; i++) {
        unsigned char b[4] = { w[i] & 255, (w[i] >> 8) & 255, (w[i] >> 16) & 255, w[i] >> 24 };
        ok = fwrite(b, 1, 4, f) == 4;
    }
    if (fclose(f)) ok = 0;
    if (!ok) { diag("cannot write \"%s\"", path); remove(path); return 1; }
    return 0;
}

/* one layer to `path` */
static int write_layer(const char *in, const char *path, const TmxLayer *l, const options *o)
{
    for (size_t i = 0; i < nmade; i++)
        if (made[i].from != in && !strcmp(made[i].path, path)) {
            diag("\"%s\" and \"%s\" both make \"%s\": convert them to different folders", made[i].from, in, path);
            return 1;
        }
    if (same_file(in, path)) { diag("output would overwrite the input \"%s\"", in); return 1; }
    if (l->flipped)
        warning("\"%s\", layer \"%s\": flip marks dropped; %d tile(s) are flipped or turned", in, l->name, l->flipped);
    if (write_words(path, l->tiles, (size_t)l->width * (size_t)l->height)) return 1;
    if (o->verbose) printf("layer \"%s\" (%dx%d) -> \"%s\"\n", l->name, l->width, l->height, path);
    struct made *more = realloc(made, (nmade + 1) * sizeof *made);
    char *copy = malloc(strlen(path) + 1);
    if (!more || !copy) { diag("out of memory"); free(copy); if (more) made = more; return 1; }
    made = more;
    made[nmade].path = strcpy(copy, path);
    made[nmade++].from = in;
    return 0;
}

/* folder + layer + ".vmap"; the folder is the first n bytes of dir ("" for the current one) */
static char *layer_path(const char *dir, size_t n, const char *layer)
{
    char *p = malloc(n + strlen(layer) + 7);
    if (!p) return NULL;
    memcpy(p, dir, n);
    if (n && dir[n - 1] != '/' && dir[n - 1] != '\\') p[n++] = '/';
    strcpy(p + n, layer);
    strcat(p + n, ".vmap");
    return p;
}

/* out: NULL (the layers go beside the map), an existing folder (they go in it) or a .vmap file (one layer) */
int convert_map(const char *in, const char *out, const options *o)
{
    TmxLayer *layer = NULL, one;
    char err[512];
    size_t n = 0, dirlen = 0;
    const char *dir = "";
    int rc = 1, file = 0;

    if (out && is_folder(out)) { dir = out; dirlen = strlen(out); }
    else if (out && vmap_name(out)) file = 1;
    else if (out) {
        diag("for a map, -o takes an existing folder or a .vmap file, not \"%s\"", out);
        return 1;
    } else {
        for (size_t i = 0; in[i]; i++) if (in[i] == '/' || in[i] == '\\') dirlen = i + 1;
        dir = in;
    }

    /* read every layer wanted before writing any */
    for (int i = 0; ; i++) {
        if (o->layer ? tmx_read(in, o->layer, &one, err, sizeof err) : tmx_read_index(in, i, &one, err, sizeof err)) {
            if (!*err) break;
            if (strstr(err, in)) diag("%s", err);
            else diag("\"%s\": %s", in, err);
            goto done;
        }
        TmxLayer *more = realloc(layer, (n + 1) * sizeof *layer);
        if (!more) { diag("out of memory"); tmx_free(&one); goto done; }
        layer = more;
        layer[n++] = one;
        if (o->layer) break;
    }

    if (file) {
        if (n > 1) {
            char names[256] = "";
            for (size_t i = 0, used = 0; i < n && used < sizeof names - 1; i++, used = strlen(names))
                snprintf(names + used, sizeof names - used, "%s\"%s\"", i ? ", " : "", layer[i].name);
            diag("\"%s\" has %u layers (%s): name one with --layer, or give -o a folder", in, (unsigned)n, names);
            goto done;
        }
        rc = write_layer(in, out, &layer[0], o);
    } else {
        rc = 0;
        for (size_t i = 0; i < n; i++) {
            if (!*layer[i].name || strpbrk(layer[i].name, "/\\")) {
                diag("\"%s\": layer \"%s\" cannot name a file: rename it in Tiled, or use --layer and -o FILE.vmap",
                     in, layer[i].name);
                rc = 1;
                continue;
            }
            char *path = layer_path(dir, dirlen, layer[i].name);
            if (!path) { diag("out of memory"); rc = 1; break; }
            rc |= write_layer(in, path, &layer[i], o);
            free(path);
        }
    }
done:
    for (size_t i = 0; i < n; i++) tmx_free(&layer[i]);
    free(layer);
    return rc;
}
