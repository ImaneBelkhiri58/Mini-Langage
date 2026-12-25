#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>

/* Lit le code IMAK (src) et ecrit le code C dans out.
   Retourne 0 si tout va bien, 1 s'il y a une erreur. */
int compile_imak(const char *src, FILE *out);

#endif
