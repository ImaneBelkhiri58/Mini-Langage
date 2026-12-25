#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include "lexer.h"
#include "parser.h"

typedef enum { T_NUMBER, T_REEL, T_PRECISION, T_CHAR, T_TXT } VarType;

typedef struct {
    char name[256];
    VarType type;
    int is_const;
} Var;

static Lexer lx;
static Token cur;          /* le mot en cours de lecture */
static FILE *out;          /* le fichier C qu'on ecrit */
static jmp_buf err_jmp;
static Var vars[256];
static int nvars = 0;
static int indent = 1;

/* ---------- erreurs ---------- */

static void error(int line, const char *msg) {
    printf("Erreur ligne %d : %s\n", line, msg);
    longjmp(err_jmp, 1);
}

static void error2(int line, const char *msg, const char *name) {
    printf("Erreur ligne %d : %s %s\n", line, msg, name);
    longjmp(err_jmp, 1);
}

/* ---------- outils ---------- */

static void advance(void) {
    cur = lexer_next(&lx);
    if (cur.type == TOK_ERROR)
        error2(cur.line, "symbole ou texte invalide :", cur.text);
}

static int is_kw(const char *s) {
    return cur.type == TOK_KEYWORD && strcmp(cur.text, s) == 0;
}

static int is_op(const char *s) {
    return cur.type == TOK_OP && strcmp(cur.text, s) == 0;
}

static void expect_kw(const char *s) {
    if (!is_kw(s)) error2(cur.line, "mot attendu :", s);
    advance();
}

static void expect_op(const char *s) {
    if (!is_op(s)) error2(cur.line, "symbole attendu :", s);
    advance();
}

static void emit_indent(void) {
    int i;
    for (i = 0; i < indent; i++) fprintf(out, "    ");
}

/* ---------- variables ---------- */

static Var *find_var(const char *name) {
    int i;
    for (i = 0; i < nvars; i++)
        if (strcmp(vars[i].name, name) == 0) return &vars[i];
    return NULL;
}

/* cur doit etre un identifiant : on verifie qu'il est declare */
static Var *need_var(void) {
    Var *v = find_var(cur.text);
    if (!v) error2(cur.line, "variable non declaree :", cur.text);
    return v;
}

static const char *c_type(VarType t) {
    switch (t) {
        case T_NUMBER:    return "int";
        case T_REEL:      return "float";
        case T_PRECISION: return "double";
        default:          return "char";   /* charactere et txt */
    }
}

static const char *printf_format(VarType t) {
    switch (t) {
        case T_NUMBER: return "%d";
        case T_CHAR:   return "%c";
        case T_TXT:    return "%s";
        default:       return "%f";        /* reel et precision */
    }
}

/* ---------- expressions : a + 1, (a >= 3) && (b < 2) ---------- */

static void parse_expr(void);

static int is_binary_op(void) {
    static const char *ops[] = { "+", "-", "*", "%", "==", "!=", "<", ">",
                                 "<=", ">=", "&&", "||", NULL };
    int i;
    if (cur.type != TOK_OP) return 0;
    for (i = 0; ops[i]; i++)
        if (strcmp(cur.text, ops[i]) == 0) return 1;
    return 0;
}

static void parse_operand(void) {
    if (is_op("-") || is_op("!")) {
        fprintf(out, "%s", cur.text);
        advance();
    }
    if (cur.type == TOK_NUMBER) {
        fprintf(out, "%s", cur.text);
        advance();
    } else if (cur.type == TOK_IDENT) {
        need_var();
        fprintf(out, "%s", cur.text);
        advance();
    } else if (is_op("(")) {
        fprintf(out, "(");
        advance();
        parse_expr();
        expect_op(")");
        fprintf(out, ")");
    } else {
        error(cur.line, "expression attendue (nombre, variable ou parenthese)");
    }
}

static void parse_expr(void) {
    parse_operand();
    while (is_binary_op()) {
        fprintf(out, " %s ", cur.text);
        advance();
        parse_operand();
    }
}

/* valeur d'une variable de type t (texte, charactere ou expression) */
static void parse_value(VarType t) {
    if (t == T_TXT) {
        if (cur.type != TOK_STRING)
            error(cur.line, "un texte entre guillemets est attendu");
        fprintf(out, "\"%s\"", cur.text);
        advance();
    } else if (t == T_CHAR && cur.type == TOK_STRING) {
        if (strlen(cur.text) != 1)
            error(cur.line, "un charactere doit contenir exactement 1 caractere");
        fprintf(out, "'%s'", cur.text);
        advance();
    } else {
        parse_expr();
    }
}

/* ---------- instructions simples ---------- */

static int type_from_kw(VarType *t) {
    if (is_kw("number"))          *t = T_NUMBER;
    else if (is_kw("reel"))       *t = T_REEL;
    else if (is_kw("precision"))  *t = T_PRECISION;
    else if (is_kw("charactere")) *t = T_CHAR;
    else if (is_kw("txt"))        *t = T_TXT;
    else return 0;
    return 1;
}

/* [constant] type nom [= valeur] */
static void parse_declaration(void) {
    int is_const = 0;
    VarType t;
    Var *v;

    if (is_kw("constant")) { is_const = 1; advance(); }
    if (!type_from_kw(&t))
        error(cur.line, "type attendu (number, reel, precision, charactere, txt)");
    advance();

    if (cur.type != TOK_IDENT) error(cur.line, "nom de variable attendu");
    if (find_var(cur.text)) error2(cur.line, "variable deja declaree :", cur.text);
    if (nvars >= 256) error(cur.line, "trop de variables");

    v = &vars[nvars++];
    strcpy(v->name, cur.text);
    v->type = t;
    v->is_const = is_const;
    advance();

    emit_indent();
    if (is_const) fprintf(out, "const ");
    fprintf(out, "%s %s", c_type(t), v->name);
    if (t == T_TXT) fprintf(out, "[256]");

    if (is_op("=")) {
        advance();
        fprintf(out, " = ");
        parse_value(t);
    } else if (is_const) {
        error(cur.line, "une constante doit avoir une valeur (= ...)");
    }
    fprintf(out, ";\n");
}

/* nom = valeur */
static void parse_assignment(void) {
    Var *v;
    char name[256];

    v = need_var();
    if (v->is_const)
        error2(cur.line, "impossible de modifier la constante :", cur.text);

    strcpy(name, cur.text);
    advance();
    expect_op("=");

    emit_indent();
    if (v->type == T_TXT) {
        fprintf(out, "strcpy(%s, ", name);
        parse_value(T_TXT);
        fprintf(out, ");\n");
    } else {
        fprintf(out, "%s = ", name);
        parse_value(v->type);
        fprintf(out, ";\n");
    }
}

/* show "texte", variable, 12 */
static void parse_show(void) {
    char fmt[4096] = "";
    char args[4096] = "";
    int first = 1;
    size_t n;
    const char *p;
    Var *v;

    advance();   /* on saute 'show' */
    for (;;) {
        if (strlen(fmt) > 3000 || strlen(args) > 3000)
            error(cur.line, "instruction 'show' trop longue");
        if (!first) strcat(fmt, " ");
        first = 0;

        if (cur.type == TOK_STRING) {
            n = strlen(fmt);
            for (p = cur.text; *p; p++) {
                if (*p == '%') fmt[n++] = '%';
                fmt[n++] = *p;
            }
            fmt[n] = '\0';
        } else if (cur.type == TOK_NUMBER) {
            strcat(fmt, cur.text);
        } else if (cur.type == TOK_IDENT) {
            v = need_var();
            strcat(fmt, printf_format(v->type));
            strcat(args, ", ");
            strcat(args, cur.text);
        } else {
            error(cur.line, "'show' attend un texte, un nombre ou une variable");
        }
        advance();

        if (is_op(",")) advance();
        else break;
    }

    emit_indent();
    fprintf(out, "printf(\"%s\\n\"%s);\n", fmt, args);
}

static const char *scanf_format(VarType t) {
    switch (t) {
        case T_NUMBER:    return "%d";
        case T_REEL:      return "%f";
        case T_PRECISION: return "%lf";
        case T_CHAR:      return " %c";
        default:          return "%255s";   /* txt : un mot */
    }
}

/* read a, b */
static void parse_read(void) {
    Var *v;

    advance();   /* on saute 'read' */
    for (;;) {
        if (cur.type != TOK_IDENT)
            error(cur.line, "'read' attend un nom de variable");
        v = need_var();
        if (v->is_const)
            error2(cur.line, "impossible de lire dans une constante :", cur.text);

        emit_indent();
        if (v->type == T_TXT)
            fprintf(out, "scanf(\"%s\", %s);\n", scanf_format(v->type), cur.text);
        else
            fprintf(out, "scanf(\"%s\", &%s);\n", scanf_format(v->type), cur.text);
        advance();

        if (is_op(",")) advance();
        else break;
    }
}

/* ---------- blocs ---------- */

static void parse_statement(void);

static int at_block_end(void) {
    return cur.type == TOK_EOF || is_kw("end") || is_kw("endcheck") ||
           is_kw("orcheck") || is_kw("otherwise") ||
           is_kw("endfor") || is_kw("endrepeat") || is_kw("again") ||
           is_kw("option") || is_kw("other") || is_kw("endchoose");
}

static void parse_block(void) {
    while (!at_block_end()) parse_statement();
}

/* check cond ... orcheck cond ... otherwise ... endcheck */
static void parse_check(void) {
    advance();   /* on saute 'check' */
    emit_indent();
    fprintf(out, "if (");
    parse_expr();
    fprintf(out, ") {\n");
    indent++; parse_block(); indent--;

    while (is_kw("orcheck")) {
        advance();
        emit_indent();
        fprintf(out, "} else if (");
        parse_expr();
        fprintf(out, ") {\n");
        indent++; parse_block(); indent--;
    }

    if (is_kw("otherwise")) {
        advance();
        emit_indent();
        fprintf(out, "} else {\n");
        indent++; parse_block(); indent--;
    }

    if (!is_kw("endcheck"))
        error(cur.line, "'endcheck' attendu pour fermer le 'check'");
    advance();
    emit_indent();
    fprintf(out, "}\n");
}

/* ---------- boucles ---------- */

static int loop_depth = 0;   /* nombre de boucles dans lesquelles on se trouve */

/* regarde en avance si le pas du 'for' est negatif, sans rien consommer */
static int step_is_negative(void) {
    Lexer saved_lx;
    Token saved_cur;
    int neg = 0;

    saved_lx = lx;
    saved_cur = cur;
    while (cur.type != TOK_EOF && !is_kw("step") && !is_kw("do"))
        cur = lexer_next(&lx);
    if (is_kw("step")) {
        cur = lexer_next(&lx);
        if (is_op("-")) neg = 1;
    }
    lx = saved_lx;
    cur = saved_cur;
    return neg;
}

/* for i from 1 to 10 [step 2] do ... endfor */
static void parse_for(void) {
    Var *v;
    char name[256];
    int neg;

    advance();   /* on saute 'for' */
    if (cur.type != TOK_IDENT)
        error(cur.line, "nom de variable attendu apres 'for'");
    v = need_var();
    if (v->type != T_NUMBER)
        error2(cur.line, "la variable du 'for' doit etre de type number :", cur.text);
    if (v->is_const)
        error2(cur.line, "impossible d'utiliser une constante dans un 'for' :", cur.text);
    strcpy(name, cur.text);
    advance();

    expect_kw("from");
    emit_indent();
    fprintf(out, "for (%s = ", name);
    parse_expr();

    neg = step_is_negative();
    expect_kw("to");
    fprintf(out, "; %s %s ", name, neg ? ">=" : "<=");
    parse_expr();

    fprintf(out, "; %s += ", name);
    if (is_kw("step")) {
        advance();
        if (is_op("-")) {
            fprintf(out, "-");
            advance();
        }
        if (cur.type != TOK_NUMBER)
            error(cur.line, "un nombre est attendu apres 'step'");
        fprintf(out, "%s", cur.text);
        advance();
    } else {
        fprintf(out, "1");
    }
    fprintf(out, ") {\n");

    expect_kw("do");
    indent++; loop_depth++;
    parse_block();
    indent--; loop_depth--;

    if (!is_kw("endfor"))
        error(cur.line, "'endfor' attendu pour fermer le 'for'");
    advance();
    emit_indent();
    fprintf(out, "}\n");
}

/* repeat (condition) do ... endrepeat */
static void parse_repeat(void) {
    advance();   /* on saute 'repeat' */
    emit_indent();
    fprintf(out, "while (");
    parse_expr();
    fprintf(out, ") {\n");

    expect_kw("do");
    indent++; loop_depth++;
    parse_block();
    indent--; loop_depth--;

    if (!is_kw("endrepeat"))
        error(cur.line, "'endrepeat' attendu pour fermer le 'repeat'");
    advance();
    emit_indent();
    fprintf(out, "}\n");
}

/* cast ... again while (condition) */
static void parse_cast(void) {
    advance();   /* on saute 'cast' */
    emit_indent();
    fprintf(out, "do {\n");
    indent++; loop_depth++;
    parse_block();
    indent--; loop_depth--;

    if (!is_kw("again"))
        error(cur.line, "'again while (...)' attendu pour fermer le 'cast'");
    advance();
    expect_kw("while");
    emit_indent();
    fprintf(out, "} while (");
    parse_expr();
    fprintf(out, ");\n");
}

/* ---------- choose ---------- */

static int switch_depth = 0;   /* nombre de 'choose' dans lesquels on se trouve */

/* valeur d'un 'option' : un nombre (eventuellement negatif) ou 1 caractere */
static void parse_option_value(void) {
    if (is_op("-")) {
        fprintf(out, "-");
        advance();
        if (cur.type != TOK_NUMBER)
            error(cur.line, "un nombre est attendu apres '-'");
    }
    if (cur.type == TOK_NUMBER) {
        fprintf(out, "%s", cur.text);
    } else if (cur.type == TOK_STRING && strlen(cur.text) == 1) {
        fprintf(out, "'%s'", cur.text);
    } else {
        error(cur.line, "'option' attend un nombre ou un caractere entre guillemets");
    }
    advance();
}

/* choose expression ... option 1 ... stop ... other ... endchoose */
static void parse_choose(void) {
    advance();   /* on saute 'choose' */
    emit_indent();
    fprintf(out, "switch (");
    parse_expr();
    fprintf(out, ") {\n");

    indent++; switch_depth++;
    while (is_kw("option")) {
        advance();
        emit_indent();
        fprintf(out, "case ");
        parse_option_value();
        fprintf(out, ":\n");
        indent++; parse_block(); indent--;
    }
    if (is_kw("other")) {
        advance();
        emit_indent();
        fprintf(out, "default:\n");
        indent++; parse_block(); indent--;
    }
    indent--; switch_depth--;

    if (!is_kw("endchoose"))
        error(cur.line, "'option', 'other' ou 'endchoose' attendu dans le 'choose'");
    advance();
    emit_indent();
    fprintf(out, "}\n");
}

/* ---------- aiguillage des instructions ---------- */

static void parse_statement(void) {
    if (is_kw("number") || is_kw("reel") || is_kw("precision") ||
        is_kw("charactere") || is_kw("txt") || is_kw("constant"))
        parse_declaration();
    else if (is_kw("show"))
        parse_show();
    else if (is_kw("read"))
        parse_read();
    else if (is_kw("check"))
        parse_check();
    else if (is_kw("choose"))
        parse_choose();
    else if (is_kw("for"))
        parse_for();
    else if (is_kw("repeat"))
        parse_repeat();
    else if (is_kw("cast"))
        parse_cast();
    else if (is_kw("stop")) {
        if (loop_depth == 0 && switch_depth == 0)
            error(cur.line, "'stop' est utilisable seulement dans une boucle ou un 'choose'");
        emit_indent();
        fprintf(out, "break;\n");
        advance();
    }
    else if (is_kw("skip")) {
        if (loop_depth == 0)
            error(cur.line, "'skip' est utilisable seulement dans une boucle");
        emit_indent();
        fprintf(out, "continue;\n");
        advance();
    }
    else if (cur.type == TOK_IDENT)
        parse_assignment();
    else
        error2(cur.line, "instruction inconnue :", cur.text);
}

/* ---------- programme complet ---------- */

int compile_imak(const char *src, FILE *output) {
    out = output;
    nvars = 0;
    indent = 1;

    if (setjmp(err_jmp)) return 1;     /* en cas d'erreur, on revient ici */

    lexer_init(&lx, src);
    advance();
    expect_kw("program");
    fprintf(out, "#include <stdio.h>\n#include <string.h>\n\nint main(void) {\n");

    parse_block();

    if (!is_kw("end"))
        error(cur.line, "'end program' attendu a la fin du programme");
    advance();
    expect_kw("program");
    if (cur.type != TOK_EOF)
        error(cur.line, "il y a du code apres 'end program'");

    fprintf(out, "    return 0;\n}\n");
    return 0;
}
