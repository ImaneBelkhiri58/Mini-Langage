#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "parser.h"

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    long size;
    char *buf;
    size_t n;

    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    rewind(f);
    buf = malloc(size + 1);
    if (!buf) { fclose(f); return NULL; }
    n = fread(buf, 1, size, f);
    buf[n] = '\0';
    fclose(f);
    return buf;
}

static int has_imak_extension(const char *path) {
    size_t len = strlen(path);
    return len > 5 && strcmp(path + len - 5, ".imak") == 0;
}

/* vrai si la fenetre de terminal a ete ouverte pour nous (double-clic) */
static int opened_by_double_click(void) {
#ifdef _WIN32
    DWORD pids[2];
    return GetConsoleProcessList(pids, 2) == 1;
#else
    return 0;
#endif
}

static int run(int argc, char **argv) {
    char *src;
    int base_len;
    char cname[512], exename[512], cmd[1200];
    FILE *out;
    int err;

    if (argc != 2) {
        printf("Usage : imak fichier.imak\n");
        return 1;
    }
    if (!has_imak_extension(argv[1])) {
        printf("Erreur : le fichier doit avoir l'extension .imak\n");
        return 1;
    }
    if (strlen(argv[1]) > 400) {
        printf("Erreur : nom de fichier trop long\n");
        return 1;
    }

    src = read_file(argv[1]);
    if (!src) {
        printf("Erreur : impossible d'ouvrir %s\n", argv[1]);
        return 1;
    }

    /* test.imak -> test.c et test.exe */
    base_len = (int)strlen(argv[1]) - 5;
    snprintf(cname, sizeof cname, "%.*s.c", base_len, argv[1]);
    snprintf(exename, sizeof exename, "%.*s.exe", base_len, argv[1]);

    out = fopen(cname, "w");
    if (!out) {
        printf("Erreur : impossible de creer %s\n", cname);
        free(src);
        return 1;
    }

    err = compile_imak(src, out);
    fclose(out);
    free(src);
    if (err) {
        remove(cname);
        return 1;
    }

    snprintf(cmd, sizeof cmd, "gcc \"%s\" -o \"%s\"", cname, exename);
    if (system(cmd) != 0) {
        printf("Erreur : la compilation avec GCC a echoue\n");
        printf("(GCC est-il bien dans le Path de Windows ?)\n");
        return 1;
    }

    printf("--- Execution ---\n");
    snprintf(cmd, sizeof cmd, "\"%s\"", exename);
    return system(cmd);
}

int main(int argc, char **argv) {
    int code = run(argc, argv);
    if (opened_by_double_click()) {
        printf("\nAppuie sur Entree pour fermer...");
        getchar();
    }
    return code;
}
