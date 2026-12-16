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
static bin_tree_node_t* GetIf();
static bin_tree_node_t* GetBlock();
static bin_tree_node_t* GetComparison();
static bin_tree_node_t* GetExpression();
static bin_tree_node_t* GetTerm();
static bin_tree_node_t* GetPrimary();
static bin_tree_node_t* GetNumber();
static bin_tree_node_t* GetPower();
static bin_tree_node_t* GetVar();
static bin_tree_node_t* GetOut();
static bin_tree_node_t* MakeNode(const token_t* token, bin_tree_node_t* left, bin_tree_node_t* right);
BinTreeErrors           BinTreeGetTreeFromFileRecDown(bin_tree_t* tree, const char* prog_filename);

#define CHECK_TOK(t)    (curr_token->token == (t))
#define CHECK_OP(op)    (curr_token->token == TOK_OP && curr_token->token_data.op_code == (op))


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
    bin_tree_node_t* instr = NULL;
    if (CHECK_TOK(TOK_IF))
    {
        instr = GetIf();
        if (instr == NULL) return NULL;
    }
    else
    {
        if (CHECK_TOK(TOK_OUT))
            instr = GetOut();
        else
            instr = GetAssigment();
        if (instr == NULL) return NULL;

        if (!CHECK_TOK(TOK_SEP)) {BinTreeRemoveSubtree(instr); return NULL;}
        curr_token++;
    }
    const token_t* sep_pos = curr_token - 1;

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
    return MakeNode(num, NULL, NULL);   // TODO: macro NUM_(n)
}

static bin_tree_node_t* GetBlock()
{
    if (!CHECK_TOK(TOK_LBRACE)) return NULL;
    curr_token++;

    bin_tree_node_t* body = GetStatements();
    if (body == NULL) return NULL;

    if (!CHECK_TOK(TOK_RBRACE)) {BinTreeRemoveSubtree(body); return NULL;}
    curr_token++;

    return body;
}

static bin_tree_node_t* GetIf()
{
    if (!CHECK_TOK(TOK_IF)) return NULL;
    const token_t* if_token = curr_token;
    curr_token++;

    if (!CHECK_TOK(TOK_LCASE)) return NULL;
    curr_token++;

    bin_tree_node_t* condition = GetComparison();
    if (condition == NULL) return NULL;

    if (!CHECK_TOK(TOK_RCASE)) {BinTreeRemoveSubtree(condition); return NULL;}
    curr_token++;

    bin_tree_node_t* then_block = GetBlock();
    if (then_block == NULL) {BinTreeRemoveSubtree(condition); return NULL;}

    if (CHECK_TOK(TOK_ELSE))
    {
        const token_t* else_token = curr_token;
        curr_token++;

        bin_tree_node_t* else_block = GetBlock();
        if (else_block == NULL) {BinTreeRemoveSubtree(condition); BinTreeRemoveSubtree(then_block); return NULL;}

        bin_tree_node_t* else_node = MakeNode(else_token, then_block, else_block);
        if (else_node == NULL)
        {
            BinTreeRemoveSubtree(condition);
            BinTreeRemoveSubtree(then_block);
            BinTreeRemoveSubtree(else_block);
            return NULL;
        }
        return MakeNode(if_token, condition, else_node);
    }
    return MakeNode(if_token, condition, then_block);
}

static bin_tree_node_t* GetComparison()
{
    bin_tree_node_t* left = GetExpression();
    if (left == NULL) return NULL;

    if (CHECK_OP(OP_EQ) || CHECK_OP(OP_NEQ) || CHECK_OP(OP_LT)
        || CHECK_OP(OP_GT) || CHECK_OP(OP_LEQ) || CHECK_OP(OP_GEQ))
    {
        const token_t* op = curr_token;
        curr_token++;
        bin_tree_node_t* right = GetExpression();
        if (right == NULL) {BinTreeRemoveSubtree(left); return NULL;}
        return MakeNode(op, left, right);
    }
    return left;
}

static bin_tree_node_t* GetAssigment()
{
    bin_tree_node_t* var = GetVar();
    if (var == NULL) return NULL;

    if (CHECK_OP(OP_AS))
    {
        const token_t* op = curr_token;
        curr_token++;
        bin_tree_node_t* val = GetExpression();
        if (val == NULL) {BinTreeRemoveSubtree(var); return NULL;}
        return MakeNode(op, var, val);  // TODO: DSL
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
        return GetVar();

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

static bin_tree_node_t* GetVar()
{
    if (!CHECK_TOK(TOK_VAR)) return NULL;

    const token_t* var = curr_token;
    curr_token++;
    return MakeNode(var, NULL, NULL);
}

static bin_tree_node_t* GetOut()
{
    if (!CHECK_TOK(TOK_OUT)) return NULL;
    const token_t* out_token = curr_token;
    curr_token++;

    if (!CHECK_TOK(TOK_LCASE)) return NULL;
    curr_token++;

    bin_tree_node_t* expr = GetComparison();
    if (expr == NULL) return NULL;

    if (!CHECK_TOK(TOK_RCASE)) {BinTreeRemoveSubtree(expr); return NULL;}
    curr_token++;
    return MakeNode(out_token, expr, NULL);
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
        case TOK_OUT:
        case TOK_RBRACE:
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
