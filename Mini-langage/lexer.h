#ifndef LEXER_H
#define LEXER_H

typedef enum {
    TOK_KEYWORD, TOK_IDENT, TOK_NUMBER, TOK_STRING,
    TOK_OP, TOK_EOF, TOK_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char text[256];
    int line;
} Token;

typedef struct {
    const char *src;
    int pos;
    int line;
} Lexer;

void lexer_init(Lexer *lx, const char *src);
Token lexer_next(Lexer *lx);
const char *token_type_name(TokenType t);

#endif
