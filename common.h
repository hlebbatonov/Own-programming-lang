
enum LANG_TOKENS
{
    TOK_EOF = 0,
    TOK_NUM,
    TOK_VAR,
    TOK_IF,
    TOK_ELSE,
    TOK_OP,
    TOK_LCASE,
    TOK_RCASE,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_SEP
};

enum LANG_OP_CODES
{
    LANG_OP_ADD, LANG_OP_SUB, LANG_OP_MUL, LANG_OP_DIV, LANG_OP_POW, LANG_OP_ASSIGN
};

union token_data_t
{
    double num_val;
    LANG_OP_CODES op_code;
    struct {const char* var_name; unsigned int name_len;} var_ident;
};

struct token_t
{
    LANG_TOKENS token;
    const char* start_pos;
    const char* end_pos;
    token_data_t token_data;
};

