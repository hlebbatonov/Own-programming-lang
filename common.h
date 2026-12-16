#ifndef COMMON_H
#define COMMON_H
#include <stddef.h>
enum LANG_TOKENS
{
    TOK_EOF = 0,
    TOK_NUM,
    TOK_VAR,
    TOK_IF,
    TOK_ELSE,
    TOK_OP,
    TOK_AS,
    TOK_LCASE,
    TOK_RCASE,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_OUT,
    TOK_SEP
};

enum OP_CODE
{
    OP_POISON = -1,
    OP_ADD = 0,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_SQRT,
    OP_EQ,
    OP_NEQ,
    OP_LT,
    OP_GT,
    OP_LEQ,
    OP_GEQ,
    OP_IF,
    OP_ELSE,
    OP_AS,
    OP_OUT,

    OP_SEQ
};


union token_data_t
{
    double num_val;
    OP_CODE op_code;
    struct {const char* var_name; unsigned int name_len;} var_ident;
};

struct token_t
{
    LANG_TOKENS token;
    const char* start_pos;
    const char* end_pos;
    token_data_t token_data;
};

struct lex_token_info_t
{
    const char* name;
    size_t name_len;
    LANG_TOKENS token;
    OP_CODE lang_op_code;
};

static const lex_token_info_t KEYWORDS_TABLE[] =
{
    {"if",   sizeof("if") - 1,   TOK_IF,   OP_IF},
    {"else", sizeof("else") - 1, TOK_ELSE, OP_ELSE},
    {"print", sizeof("print") - 1, TOK_OUT,  OP_OUT},
    {"sqrt", sizeof("sqrt") - 1, TOK_OP, OP_SQRT}
};
static const size_t KEYWORDS_TABLE_SIZE = sizeof(KEYWORDS_TABLE) / sizeof(KEYWORDS_TABLE[0]);

static const lex_token_info_t SYMBOLS_TABLE[] =
{
    {"==", sizeof("==") - 1, TOK_OP,     OP_EQ},
    {"!=", sizeof("!=") - 1, TOK_OP,     OP_NEQ},
    {"<=", sizeof("<=") - 1, TOK_OP,     OP_LEQ},
    {">=", sizeof(">=") - 1, TOK_OP,     OP_GEQ},

    {"(", sizeof("(") - 1,   TOK_LCASE,  OP_POISON},
    {")", sizeof(")") - 1,   TOK_RCASE,  OP_POISON},
    {"{", sizeof("{") - 1,   TOK_LBRACE, OP_POISON},
    {"}", sizeof("}") - 1,   TOK_RBRACE, OP_SEQ},

    {";", sizeof(";") - 1,   TOK_SEP,    OP_SEQ},

    {"=", sizeof("=") - 1,   TOK_OP,     OP_AS},
    {"<", sizeof("<") - 1,   TOK_OP,     OP_LT},
    {">", sizeof(">") - 1,   TOK_OP,     OP_GT},
    {"+", sizeof("+") - 1,   TOK_OP,     OP_ADD},
    {"-", sizeof("-") - 1,   TOK_OP,     OP_SUB},
    {"*", sizeof("*") - 1,   TOK_OP,     OP_MUL},
    {"/", sizeof("/") - 1,   TOK_OP,     OP_DIV}
};

static const size_t SYMBOLS_TABLE_SIZE = sizeof(SYMBOLS_TABLE) / sizeof(SYMBOLS_TABLE[0]);

#endif
