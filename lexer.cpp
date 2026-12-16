#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <ctype.h>
#include "binary_tree.h"
#include "common.h"
#include "lexer.h"
#include <assert.h>

const size_t MAX_NUM_OF_TOKENS = 16384;

static token_t MakeToken(LANG_TOKENS token_type, const char* start, const char* end, token_data_t data);
static void LexerParseWord(const char** curr_pos, token_t* token);
static bool LexerTryParseSymbol(const char** curr_pos, token_t* token);
static void LexerParseNumber(const char** curr_pos, token_t* token);

static const lex_token_info_t* LexerGetFromTable(const lex_token_info_t* table, size_t table_size,
                                                 const char* token_str, size_t token_str_len);

static token_t MakeToken(LANG_TOKENS token_type, const char* start, const char* end, token_data_t data)
{
    assert(start != NULL); assert(end != NULL);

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

    size_t token_len = (size_t)(*curr_pos - start_pos);
    token_data_t token_data = {};
    const lex_token_info_t* word = LexerGetFromTable(KEYWORDS_TABLE, KEYWORDS_TABLE_SIZE,
                                                                 start_pos, token_len);
    if (word != NULL)
    {
        token_data.op_code = word->lang_op_code;
        *token = MakeToken(word->token, start_pos, *curr_pos, token_data);
        return;
    }
    token_data.var_ident.var_name = start_pos;
    token_data.var_ident.name_len = (unsigned int)token_len;
    *token = MakeToken(TOK_VAR, start_pos, *curr_pos, token_data);
}

static bool LexerTryParseSymbol(const char** curr_pos, token_t* token)
{
    const lex_token_info_t* sym = LexerGetFromTable(SYMBOLS_TABLE, SYMBOLS_TABLE_SIZE, *curr_pos, 2);
    if (sym == NULL) sym = LexerGetFromTable(SYMBOLS_TABLE, SYMBOLS_TABLE_SIZE, *curr_pos, 1);
    if (sym == NULL) return false;

    token_data_t token_data = {};
    token_data.op_code = sym->lang_op_code;

    *token = MakeToken(sym->token, *curr_pos, *curr_pos + sym->name_len, token_data);
    *curr_pos += sym->name_len;
    return true;
}

static void LexerParseNumber(const char** curr_pos, token_t* token)
{
    const char* start_pos = *curr_pos;
    char* end_num = NULL;
    double val = strtod(*curr_pos, &end_num);
    // TODO: if(end_num == curr_pos) {error}
    *curr_pos = (const char*)end_num;
    token_data_t token_data = {};
    token_data.num_val = val;

    *token = MakeToken(TOK_NUM, start_pos, *curr_pos, token_data);
}

token_t* LexerGetTokensArr(const char* buffer)
{
    if (buffer == NULL) {fprintf(stderr, "Error: input buffer is NULL\n"); return NULL;}

    // TODO: realloc *2
    token_t* tokens = (token_t*)calloc(MAX_NUM_OF_TOKENS, sizeof(token_t));
    if (tokens == NULL) {fprintf(stderr, "Error: calloc for tokens arr failed\n"); return NULL;}

    size_t curr_num_of_tokens = 0;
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
            // return bool from LexerParseWord
            LexerParseWord(&curr_pos, cur_tok);
            curr_num_of_tokens++;
        }
        else if (LexerTryParseSymbol(&curr_pos, cur_tok))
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

    token_t* realloc_tokens = (token_t*)realloc(tokens, curr_num_of_tokens * sizeof(token_t));
    if (realloc_tokens == NULL)
    {
        fprintf(stderr, "Error: realloc for tokens arr failed\n");
        free(tokens);
        return NULL;
    }
    tokens = realloc_tokens;
    return tokens;
}

static const lex_token_info_t* LexerGetFromTable(const lex_token_info_t* table, size_t table_size,
                                                 const char* token_str, size_t token_str_len)
{
    for (size_t i = 0; i < table_size; i++)
    {
        if (table[i].name_len != token_str_len)
            continue;
        if (strncmp(token_str, table[i].name, table[i].name_len) == 0)
            return &table[i];
    }

    return NULL;
}
