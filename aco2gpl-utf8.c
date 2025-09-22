/* aco2gpl-utf8.c - Converts a Photoshop palette to a GIMP palette
 *
 * This software is a fork of aco2gpl.c by baskerville.
 * 
 * Copyright(C) 2006 Salvatore Sanfilippo <antirez at gmail dot com>
 * Copyright(C) 2010 Mindscratch
 * Copyright(C) 2011 baskerville
 * Copyright(C) 2024 Emaki Sorano
 * All Rights Reserved.
 *
 * This software is released under the GPL license version 2
 * Read the LICENSE file in this software distribution for
 * more information.
 *
 * --- NO WARRANTY CLAUSE ---
 * This program is provided AS IS without any warranty of any kind,
 * either expressed or implied, including, but not limited to,
 * the implied warranties of merchantability and fitness for a particular purpose.
 * In no event shall the author be liable for any damages resulting from the use of this software.
 * 
 * --- REVISION HISTORY ---
 *
 * This version of the program has been modified and improved to enhance
 * memory management, error handling, and overall robustness compared
 * to the original implementation.
 *
 * Additional changes:
 * - UTF-8 support (handles color names with multibyte characters such as Japanese).
 * - Automatic palette name generation in GPL format based on input filename.
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h> // Windows API
#include <sys/stat.h>
#else
#include <unistd.h>
#endif

/* ACO Color Entry */
struct acoentry {
    unsigned char r, g, b;
    char *name; /* UTF-8 encoded, NULL if no name available */
};

struct aco {
    int ver;    /* ACO file version: 1 or 2 */
    int len;    /* number of colors */
    struct acoentry *color;
};

/* Safe malloc */
void *acomalloc(size_t len) {
    void *ptr = malloc(len);
    if (!ptr) {
        fprintf(stderr, "Out of memory!\n");
        exit(1);
    }
    return ptr;
}

/* Read 16-bit big-endian word */
int readword(FILE *fp) {
    unsigned char buf[2];
    int retval = fread(buf, 1, 2, fp);
    if (retval < 2) return -1;
    return (buf[0] << 8) | buf[1];
}

/* Read word or exit on EOF */
int mustreadword(FILE *fp) {
    int w = readword(fp);
    if (w == -1) {
        fprintf(stderr, "Unexpected end of file!\n");
        exit(1);
    }
    return w;
}

/* UTF-16BE to UTF-8 conversion */
int utf16_to_utf8(int c, char *out, int buflen) {
    if (buflen <= 0) return 0;
    if (c <= 0x7F) {
        if (buflen < 1) return 0;
        out[0] = (char)c;
        return 1;
    } else if (c <= 0x7FF) {
        if (buflen < 2) return 0;
        out[0] = (char)(0xC0 | ((c >> 6) & 0x1F));
        out[1] = (char)(0x80 | (c & 0x3F));
        return 2;
    } else {
        if (buflen < 3) return 0;
        out[0] = (char)(0xE0 | ((c >> 12) & 0x0F));
        out[1] = (char)(0x80 | ((c >> 6) & 0x3F));
        out[2] = (char)(0x80 | (c & 0x3F));
        return 3;
    }
}

/* Convert one color entry */
int convertcolor(FILE *fp, int ver, int *r, int *g, int *b, char *name, int buflen) {
    int cspace = mustreadword(fp);

    if (cspace != 0) {
        for (int j = 0; j < 4; j++) mustreadword(fp);
        if (ver == 2) {
            mustreadword(fp);
            int namelen = mustreadword(fp);
            for (int j = 0; j < namelen; j++) mustreadword(fp);
        }
        fprintf(stderr, "Non RGB color (colorspace %d) skipped\n", cspace);
        return 1;
    }

    *r = mustreadword(fp)/256;
    *g = mustreadword(fp)/256;
    *b = mustreadword(fp)/256;
    mustreadword(fp); // skip Z

    if (ver == 1) return 0;

    mustreadword(fp); // skip unknown
    int namelen = mustreadword(fp);
    int count = 0;

    for (int j = 0; j < namelen - 1; j++) {
        int c = mustreadword(fp);
        if (c == 0 || c == 0xFEFF) continue; // skip null or BOM
        int written = utf16_to_utf8(c, name + count, buflen - count - 1);
        count += written;
        if (count >= buflen - 1) break;
    }
    name[count] = '\0';
    mustreadword(fp); // skip null terminator

    return 0;
}

/* Generate GIMP Palette output */
void gengpl(struct aco *aco, FILE *outfp, const char *palette_name) {
    fprintf(outfp, "GIMP Palette\nName: %s\nColumns: 16\n#", palette_name);

    for (int j = 0; j < aco->len; j++) {
        int r = aco->color[j].r;
        int g = aco->color[j].g;
        int b = aco->color[j].b;
        char *name = aco->color[j].name;
        if (!name || strlen(name) == 0) name = "Untitled";
        fprintf(outfp, "\n%d %d %d\t%s", r, g, b, name);
    }
    fprintf(outfp, "\n");
}

/* Free ACO structure and its contents */
void freeaco(struct aco *aco) {
    if (!aco) return;
    for (int j = 0; j < aco->len; j++) {
        free(aco->color[j].name);
    }
    free(aco->color);
    free(aco);
}

/* Read ACO file */
struct aco *readaco(FILE *infp) {
    int ver = readword(infp);
    if (ver == -1) {
        fprintf(stderr, "Error: Failed to read ACO version.\n");
        return NULL;
    }

    fprintf(stderr, "Reading ACO stream version: ");
    if (ver == 1) fprintf(stderr, "1 (Photoshop < 7.0)\n");
    else if (ver == 2) fprintf(stderr, "2 (Photoshop >= 7.0)\n");
    else {
        fprintf(stderr, "Unknown ACO version %d\n", ver);
        return NULL; // Unknown version is handled as an error
    }

    int colors = readword(infp);
    if (colors == -1) {
        fprintf(stderr, "Error: Failed to read number of colors.\n");
        return NULL;
    }
    fprintf(stderr, "%d colors in this file\n", colors);

    struct aco *aco = acomalloc(sizeof(*aco));
    aco->len = colors;
    aco->color = acomalloc(sizeof(struct acoentry) * aco->len);
    aco->ver = ver;

    for (int j = 0; j < colors; j++) {
        int r, g, b;
        char name[512];
        aco->color[j].name = NULL; // Initialize to NULL to handle skipped entries
        if (convertcolor(infp, ver, &r, &g, &b, name, sizeof(name))) continue;

        aco->color[j].r = r;
        aco->color[j].g = g;
        aco->color[j].b = b;
        aco->color[j].name = strdup(name);
    }
    return aco;
}

int main(int argc, char *argv[]) {
    FILE *infp = stdin;
    FILE *outfp = stdout;
    char palette_name[256] = "Converted ACO Palette";

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    if (argc == 3) {
        if (strcmp(argv[1], argv[2]) == 0) {
            fprintf(stderr, "Error: Input file and output file cannot be the same.\n");
            return 1;
        }
        if (access(argv[2], F_OK) == 0) {
            fprintf(stderr, "Error: File '%s' already exists. Aborting to prevent overwrite.\n", argv[2]);
            return 1;
        }
        infp = fopen(argv[1], "rb");
        if (!infp) {
            fprintf(stderr, "Cannot open input file: %s (%s)\n", argv[1], strerror(errno));
            return 1;
        }
        outfp = fopen(argv[2], "wb");
        if (!outfp) {
            fprintf(stderr, "Cannot open output file: %s (%s)\n", argv[2], strerror(errno));
            fclose(infp);
            return 1;
        }

        const char *filename = strrchr(argv[1], '/');
        if (!filename) filename = strrchr(argv[1], '\\');
        filename = (filename) ? filename + 1 : argv[1];

        strncpy(palette_name, filename, sizeof(palette_name) - 1);
        palette_name[sizeof(palette_name) - 1] = '\0';

        char *dot = strrchr(palette_name, '.');
        if (dot) *dot = '\0';
    }

    struct aco *aco1 = NULL, *aco2 = NULL;
    
    aco1 = readaco(infp);
    if (aco1) {
        aco2 = readaco(infp);
    } else {
        // First readaco failed, no point in continuing
        goto cleanup;
    }

    fprintf(stderr, "Generating GPL...\n");

    if (aco2) {
        gengpl(aco2, outfp, palette_name);
    } else if (aco1) {
        gengpl(aco1, outfp, palette_name);
    } else {
        fprintf(stderr, "No data!");
    }

cleanup:
    if (argc == 3) {
        if (infp) fclose(infp);
        if (outfp) fclose(outfp);
    }

    freeaco(aco1);
    freeaco(aco2);

    return 0;
}