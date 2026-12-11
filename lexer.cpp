#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <ctype.h>
#include "binary_tree.h"
#include "common.h"

const unsigned int MAX_NUM_OF_TOKENS = 16384;

static token_t MakeToken(LANG_TOKENS token_type, const char* start, const char* end, token_data_t data)
{
    token_t token = {};
    token.token = token_type;
    token.start_pos = start;
    token.end_pos = end;
    token.token_data = data;
    return token;
}

static void LexerParseWord(const char** curr_pos, token_t* token)
{
    const char* start_pos = *curr_pos;
    while (isalnum((unsigned char)**curr_pos) || **curr_pos == '_') {(*curr_pos)++;}

    unsigned int token_len = (unsigned int)(*curr_pos - start_pos);
    token->start_pos = start_pos;
    token->end_pos = *curr_pos;

    if (token_len == 2 && strncmp(start_pos, "if", 2) == 0)
        token->token = TOK_IF;
    else if (token_len == 4 && strncmp(start_pos, "else", 4) == 0)
        token->token = TOK_ELSE;
    else
    {
        token->token = TOK_VAR;
        token->token_data.var_ident.var_name = start_pos;
        token->token_data.var_ident.name_len = token_len;
    }
}

static bool LexerTryParseBracketOrSep(const char** curr_pos, token_t* token)
{
    char ch = **curr_pos;
    if (ch != '(' && ch != ')' && ch != '{' && ch != '}' && ch != INSTR_SEPARATOR)
        return false;

    token->start_pos = *curr_pos;
    token->end_pos = *curr_pos + 1;

    switch (ch)
    {
        case '(': token->token = TOK_LCASE;  break;
        case ')': token->token = TOK_RCASE;  break;
        case '{': token->token = TOK_LBRACE; break;
        case '}': token->token = TOK_RBRACE; break;
        case INSTR_SEPARATOR: token->token = TOK_SEP; break;
    }

    (*curr_pos)++;
    return true;
}

static bool LexerTryParseOperator(const char** curr_pos, token_t* token)
{
    char ch = **curr_pos;
    if (ch != '=' && ch != '+' && ch != '-' && ch != '*' && ch != '/' && ch != '^')
        return false;

    const char* start_pos = *curr_pos;
    const char* end_pos = *curr_pos + 1;
    token_data_t token_data = {};

    switch (ch)
    {
        case '=': token_data.op_code = LANG_OP_ASSIGN; break;
        case '+': token_data.op_code = LANG_OP_ADD;    break;
        case '-': token_data.op_code = LANG_OP_SUB;    break;
        case '*': token_data.op_code = LANG_OP_MUL;    break;
        case '/': token_data.op_code = LANG_OP_DIV;    break;
        case '^': token_data.op_code = LANG_OP_POW;    break;
    }

    *token = MakeToken(TOK_OP, start_pos, end_pos, token_data);

    (*curr_pos)++;
    return true;
}

static void LexerParseNumber(const char** curr_pos, token_t* token)
{
    const char* start_pos = *curr_pos;
    char* end_num = NULL;
    double val = strtod(*curr_pos, &end_num);
    *curr_pos = (const char*)end_num;
    token_data_t token_data = {};
    token_data.num_val = val;

    *token = MakeToken(TOK_NUM, start_pos, *curr_pos, token_data);
}

token_t* LexerGetTokensArr(const char* buffer, unsigned int* num_of_tokens)
{
    if (buffer == NULL) {fprintf(stderr, "Error: input buffer is NULL\n"); return NULL;}

    token_t* tokens = (token_t*)calloc(MAX_NUM_OF_TOKENS, sizeof(token_t));
    if (tokens == NULL) {fprintf(stderr, "Error: calloc for tokens arr failed\n"); return NULL;}

    unsigned int curr_num_of_tokens = 0;
    const char* curr_pos = buffer;

    while (*curr_pos != '\0')
    {
        BinTreeSkipSpaces(&curr_pos);
        if (*curr_pos == '\0') break;

        if (curr_num_of_tokens >= MAX_NUM_OF_TOKENS - 1)
        {
            fprintf(stderr, "Error: too many tokens\n");
            free(tokens);
            return NULL;
        }

        token_t* cur_tok = &tokens[curr_num_of_tokens];

        if (isalpha((unsigned char)*curr_pos) || *curr_pos == '_')
        {
            LexerParseWord(&curr_pos, cur_tok);
            curr_num_of_tokens++;
        }
        else if (LexerTryParseBracketOrSep(&curr_pos, cur_tok))
        {
            curr_num_of_tokens++;
        }
        else if (LexerTryParseOperator(&curr_pos, cur_tok))
        {
            curr_num_of_tokens++;
        }
        else if (isdigit((unsigned char)*curr_pos))
        {
            LexerParseNumber(&curr_pos, cur_tok);
            curr_num_of_tokens++;
        }
        else
        {
            fprintf(stderr, "Syntax error: unexpected char '%c'\n", *curr_pos);
            free(tokens);
            return NULL;
        }
    }

    token_data_t eof_data = {};
    tokens[curr_num_of_tokens++] = MakeToken(TOK_EOF, curr_pos, curr_pos, eof_data);

    if (num_of_tokens != NULL) *num_of_tokens = curr_num_of_tokens;

    token_t* realloc_tokens = (token_t*)realloc(tokens, curr_num_of_tokens * sizeof(token_t));
    if (realloc_tokens == NULL) {fprintf(stderr, "Error: realloc for tokens arr failed\n"); free(tokens); return NULL;}
    tokens = realloc_tokens;
    return tokens;
}
