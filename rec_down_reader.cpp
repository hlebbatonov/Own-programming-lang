#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include "binary_tree.h"
#include "common.h"
#include "lexer.h"

static const token_t* curr_token = NULL;

static bin_tree_node_t* GetStatements();
static bin_tree_node_t* GetGrammar(const token_t* curr_token);
static bin_tree_node_t* GetAssigment();
static bin_tree_node_t* GetExpression();
static bin_tree_node_t* GetTerm();
static bin_tree_node_t* GetPrimary();
static bin_tree_node_t* GetNumber();
static bin_tree_node_t* GetPower();
static bin_tree_node_t* GetId();
static bin_tree_node_t* MakeNode(const token_t* token, bin_tree_node_t* left, bin_tree_node_t* right);
BinTreeErrors           BinTreeGetTreeFromFileRecDown(bin_tree_t* tree, const char* prog_filename);

#define CUR_TOK         (curr_token)
#define CHECK_TOK(t)    (CUR_TOK->token == (t))
#define CHECK_OP(op)    (CUR_TOK->token == TOK_OP && CUR_TOK->token_data.op_code == (op))


BinTreeErrors BinTreeGetTreeFromFileRecDown(bin_tree_t* tree, const char* prog_filename)
{
    if (tree == NULL)
    {
        fprintf(stderr, "Error: got NULL tree pointer\n");
        return BIN_TREE_ERR_NULL_POINTER;
    }

    if (prog_filename == NULL)
    {
        fprintf(stderr, "Error: program filename crashed\n");
        return BIN_TREE_ERR_FILE_NOT_OPENED;
    }

    FILE* prog_file = fopen(prog_filename, "r");
    if (prog_file == NULL)
    {
        fprintf(stderr, "Error: no such file <%s>\n", prog_filename);
        return BIN_TREE_ERR_FILE_NOT_OPENED;
    }

    struct stat prog_file_stat = {};
    if (stat(prog_filename, &prog_file_stat) != 0)
    {
        fprintf(stderr, "Error: can't get size of file <%s>: %s\n", prog_filename, strerror(errno));
        fclose(prog_file);
        return BIN_TREE_ERR_FILE_NOT_OPENED;
    }

    size_t prog_file_size = (size_t)prog_file_stat.st_size;
    char* buffer = (char*)calloc(prog_file_size + 1, sizeof(char));
    if (buffer == NULL)
    {
        fprintf(stderr, "Error: calloc failed for file buffer\n");
        fclose(prog_file);
        return BIN_TREE_ERR_NODE_CALLOC_ERROR;
    }

    size_t bytes_read = fread(buffer, sizeof(char), prog_file_size, prog_file);
    buffer[bytes_read] = '\0';
    fclose(prog_file);

    token_t* arr_of_tokens = LexerGetTokensArr(buffer);
    if (arr_of_tokens == NULL) return BIN_TREE_ERR_NODE_CALLOC_ERROR;

    bin_tree_node_t* new_root = GetGrammar(arr_of_tokens);
    if (new_root == NULL)
    {
        fprintf(stderr, "Syntax error at pos %d (near '%u')\n",
                (int)(curr_token - arr_of_tokens), curr_token->token);
        BinTreeRemove(tree);
        free(buffer);
        return BIN_TREE_SYNTAX_ERR;
    }
    tree->root = new_root;
    tree->num_of_nodes = BinTreeCountNodes(tree->root);
    free(buffer);
    return BIN_TREE_ERR_OK;
}

static bin_tree_node_t* GetGrammar(const token_t* arr)
{
    if (arr == NULL) return NULL;
    curr_token = arr;
    if (CHECK_TOK(TOK_EOF)) return NULL;

    bin_tree_node_t* root = GetStatements();
    if (root == NULL) return NULL;

    if (!CHECK_TOK(TOK_EOF)) {BinTreeRemoveSubtree(root); return NULL;}

    return root;
}

static bin_tree_node_t* GetStatements()
{
    if (CHECK_TOK(TOK_EOF) || CHECK_TOK(TOK_RBRACE)) return NULL;
    bin_tree_node_t* instr = GetAssigment();
    if (instr == NULL) return NULL;
    if (!CHECK_TOK(TOK_SEP)) { BinTreeRemoveSubtree(instr); return NULL; }
    const token_t* sep_pos = curr_token;
    curr_token++;

    if (CHECK_TOK(TOK_EOF) || CHECK_TOK(TOK_RBRACE)) return instr;

    bin_tree_node_t* next_statems = GetStatements();
    if (next_statems == NULL) {BinTreeRemoveSubtree(instr); return NULL;}

    bin_tree_node_t* seq_node = MakeNode(sep_pos, instr, next_statems);
    if (seq_node == NULL)
    {
        BinTreeRemoveSubtree(instr);
        BinTreeRemoveSubtree(next_statems);
        return NULL;
    }
    return seq_node;

}

static bin_tree_node_t* GetNumber()
{
    if (!CHECK_TOK(TOK_NUM)) return NULL;
    const token_t* num = curr_token;
    curr_token++;
    return MakeNode(num, NULL, NULL);
}

static bin_tree_node_t* GetAssigment()
{
    bin_tree_node_t* var = GetId();
    if (var == NULL) return NULL;

    if (CHECK_OP(OP_AS))
    {
        const token_t* op = curr_token;
        curr_token++;
        bin_tree_node_t* val = GetExpression();
        if (val == NULL) {BinTreeRemoveSubtree(var); return NULL;}
        return MakeNode(op, var, val);
    }

    BinTreeRemoveSubtree(var);
    return NULL;
}

static bin_tree_node_t* GetExpression()
{
    bin_tree_node_t* val = GetTerm();
    if (val == NULL) return NULL;
    while (CHECK_OP(OP_ADD) || CHECK_OP(OP_SUB))
    {
        const token_t* op = curr_token;
        curr_token++;
        bin_tree_node_t* val_next = GetTerm();
        if (val_next == NULL) {BinTreeRemoveSubtree(val); return NULL;}
        val = MakeNode(op, val, val_next);
    }
    return val;
}

static bin_tree_node_t* GetTerm()
{
    bin_tree_node_t* val = GetPower();
    if (val == NULL) return NULL;
    while (CHECK_OP(OP_MUL) || CHECK_OP(OP_DIV))
    {
        const token_t* op = curr_token;
        curr_token++;
        bin_tree_node_t* val_next = GetPower();
        if (val_next == NULL) {BinTreeRemoveSubtree(val); return NULL;}
        val = MakeNode(op, val, val_next);
    }
    return val;
}

static bin_tree_node_t* GetPrimary()
{
    bin_tree_node_t* val = 0;
    if (CHECK_TOK(TOK_LCASE))
    {
        curr_token++;
        val = GetExpression();
        if (val == NULL) return NULL;
        if (!CHECK_TOK(TOK_RCASE)) {BinTreeRemoveSubtree(val); return NULL;}
        curr_token++;
        return val;
    }
    else if (CHECK_TOK(TOK_VAR))
        return GetId();

    else return GetNumber();
}

static bin_tree_node_t* GetPower()
{
    bin_tree_node_t* val = GetPrimary();
    if (val == NULL) return NULL;
    if (CHECK_OP(OP_POW))
    {
        const token_t* op = curr_token;
        curr_token++;
        bin_tree_node_t* val_next = GetPower();
        if (val_next == NULL) {BinTreeRemoveSubtree(val); return NULL;}
        val = MakeNode(op, val, val_next);

    }
    return val;
}

static bin_tree_node_t* GetId()
{
    if (!CHECK_TOK(TOK_VAR)) return NULL;

    const token_t* start_pos = curr_token;
    curr_token++;

    if (CHECK_TOK(TOK_LCASE))
    {
        curr_token++;
        bin_tree_node_t* arg = GetExpression();
        if (arg == NULL) return NULL;

        if (!CHECK_TOK(TOK_RCASE))
        {
            BinTreeRemoveSubtree(arg);
            return NULL;
        }
        curr_token++;

        return MakeNode(start_pos, arg, NULL);
    }

    return MakeNode(start_pos, NULL, NULL);
}

static bin_tree_node_t* MakeNode(const token_t* token, bin_tree_node_t* left, bin_tree_node_t* right)
{
    if (token == NULL) return NULL;

    bin_tree_elem_t elem = {};
    NodeType type = POISON_TYPE;

    switch (token->token)
    {
        case TOK_NUM:
            type = NUM;
            elem.num = token->token_data.num_val;
            break;

        case TOK_VAR:
            type = VAR;
            elem.var_info.name = token->token_data.var_ident.var_name;
            elem.var_info.len  = token->token_data.var_ident.name_len;
            break;

        case TOK_OP:
        case TOK_IF:
        case TOK_ELSE:
        case TOK_SEP:
            type = OPERAND;
            elem.operand = token->token_data.op_code;
            break;

        default:
            return NULL;
    }

    bin_tree_node_t* node = BinTreeCreateNode(elem, type, NULL, left, right);
    if (node == NULL) return NULL;

    if (left != NULL)  left->parent = node;
    if (right != NULL) right->parent = node;

    return node;
}
