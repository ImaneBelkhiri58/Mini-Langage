#include <ctype.h>
#include <string.h>
#include "lexer.h"

static const char *KEYWORDS[] = {
    "number", "reel", "precision", "charactere", "constant", "txt", "use",
    "program", "end", "show", "read",
    "check", "endcheck", "otherwise", "orcheck",
    "choose", "endchoose", "option", "other", "stop", "skip",
    "for", "from", "to", "step", "do", "endfor",
    "repeat", "endrepeat", "cast", "again", "while",
    NULL
};

static int is_keyword(const char *w) {
    int i;
    for (i = 0; KEYWORDS[i]; i++)
        if (strcmp(w, KEYWORDS[i]) == 0) return 1;
    return 0;
}

void lexer_init(Lexer *lx, const char *src) {
    lx->src = src;
    lx->pos = 0;
    lx->line = 1;
}

static Token make(TokenType t, const char *text, int line) {
    Token tk;
    tk.type = t;
    strncpy(tk.text, text, 255);
    tk.text[255] = '\0';
    tk.line = line;
    return tk;
}

const char *token_type_name(TokenType t) {
    switch (t) {
        case TOK_KEYWORD: return "MOT-CLE";
        case TOK_IDENT:   return "IDENT";
        case TOK_NUMBER:  return "NOMBRE";
        case TOK_STRING:  return "TEXTE";
        case TOK_OP:      return "SYMBOLE";
        case TOK_EOF:     return "FIN";
        default:          return "ERREUR";
    }
}

Token lexer_next(Lexer *lx) {
    char c;
    int line, start_line, n;
    char buf[256];
    char two[3];
    char one[2];

    /* 1. ignorer espaces et commentaires */
    for (;;) {
        c = lx->src[lx->pos];
        if (c == '\n') { lx->line++; lx->pos++; }
        else if (c == ' ' || c == '\t' || c == '\r') lx->pos++;
        else if (c == '#') {                       /* commentaire ligne */
            while (lx->src[lx->pos] && lx->src[lx->pos] != '\n') lx->pos++;
        }
        else if (c == '/') {                       /* commentaire /.../ */
            start_line = lx->line;
            lx->pos++;
            while (lx->src[lx->pos] && lx->src[lx->pos] != '/') {
                if (lx->src[lx->pos] == '\n') lx->line++;
                lx->pos++;
            }
            if (lx->src[lx->pos] == '\0')
                return make(TOK_ERROR, "commentaire /.../ non ferme", start_line);
            lx->pos++;
        }
        else break;
    }

    line = lx->line;
    c = lx->src[lx->pos];

    if (c == '\0') return make(TOK_EOF, "EOF", line);

    /* 2. mots et identifiants */
    if (isalpha((unsigned char)c) || c == '_') {
        n = 0;
        while ((isalnum((unsigned char)lx->src[lx->pos]) || lx->src[lx->pos] == '_') && n < 255)
            buf[n++] = lx->src[lx->pos++];
        buf[n] = '\0';
        return make(is_keyword(buf) ? TOK_KEYWORD : TOK_IDENT, buf, line);
    }

    /* 3. nombres (entiers ou avec un point decimal) */
    if (isdigit((unsigned char)c)) {
        n = 0;
        while (isdigit((unsigned char)lx->src[lx->pos]) && n < 255)
            buf[n++] = lx->src[lx->pos++];
        if (lx->src[lx->pos] == '.' && isdigit((unsigned char)lx->src[lx->pos + 1])) {
            buf[n++] = lx->src[lx->pos++];
            while (isdigit((unsigned char)lx->src[lx->pos]) && n < 255)
                buf[n++] = lx->src[lx->pos++];
        }
        buf[n] = '\0';
        return make(TOK_NUMBER, buf, line);
    }

    /* 4. textes entre guillemets */
    if (c == '"') {
        n = 0;
        lx->pos++;
        while (lx->src[lx->pos] && lx->src[lx->pos] != '"' && lx->src[lx->pos] != '\n') {
            if (n < 255) buf[n++] = lx->src[lx->pos];
            lx->pos++;
        }
        if (lx->src[lx->pos] != '"')
            return make(TOK_ERROR, "texte non ferme (guillemet manquant)", line);
        lx->pos++;
        buf[n] = '\0';
        return make(TOK_STRING, buf, line);
    }

    /* 5. symboles a deux caracteres */
    two[0] = c;
    two[1] = lx->src[lx->pos + 1];
    two[2] = '\0';
    if (!strcmp(two, "==") || !strcmp(two, "!=") || !strcmp(two, "<=") ||
        !strcmp(two, ">=") || !strcmp(two, "&&") || !strcmp(two, "||")) {
        lx->pos += 2;
        return make(TOK_OP, two, line);
    }

    /* 6. symboles a un caractere */
    one[0] = c;
    one[1] = '\0';
    lx->pos++;
    if (strchr("+-*%=<>!(){}[],;:", c))
        return make(TOK_OP, one, line);

    /* 7. caractere inconnu */
    return make(TOK_ERROR, one, line);
}
