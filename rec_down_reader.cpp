#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include "binary_tree.h"
#include "common.h"

static const char* curr_pos = NULL;

static bin_tree_node_t* GetStatements();
static bin_tree_node_t* GetGrammar(const char* curr_pos);
static bin_tree_node_t* GetAssigment();
static bin_tree_node_t* GetIfStatement();
static bin_tree_node_t* GetExpression();
static bin_tree_node_t* GetTerm();
static bin_tree_node_t* GetPrimary();
static bin_tree_node_t* GetNumber();
static bin_tree_node_t* GetPower();
static bin_tree_node_t* GetId();
static bin_tree_node_t* MakeNode(const char* start_pos, const char* end_pos,
                                 bin_tree_node_t* left, bin_tree_node_t* right);

#define CUR_TOK         (tokens[curr_idx])
#define CHECK_TOK(t)    (CUR_TOK.token == (t))
#define CHECK_OP(op)    (CUR_TOK.token == TOK_OP && CUR_TOK.token_data.op_code == (op))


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

    bin_tree_node_t* new_root = GetGrammar(buffer);
    if (new_root == NULL)
    {
        fprintf(stderr, "Syntax error at pos %d (near '%c')\n", (int)(curr_pos - buffer), *curr_pos);
        BinTreeRemove(tree);
        free(buffer);
        return BIN_TREE_SYNTAX_ERR;
    }
    tree->root = new_root;
    tree->num_of_nodes = BinTreeCountNodes(tree->root);
    free(buffer);
    return BIN_TREE_ERR_OK;
}

static bin_tree_node_t* GetGrammar(const char* str)
{
    if (str == NULL) return NULL;
    curr_pos = str;

    BinTreeSkipSpaces(&curr_pos);
    if (*curr_pos == '\0') return NULL;

    return GetStatements();
}

static bin_tree_node_t* GetStatements()
{
    BinTreeSkipSpaces(&curr_pos);
    if (*curr_pos == '\0' || *curr_pos == '}') return NULL;
    bin_tree_node_t* instr = GetAssigment();
    if (instr == NULL) return NULL;
    BinTreeSkipSpaces(&curr_pos);
    if (*curr_pos != INSTR_SEPARATOR) {BinTreeRemoveSubtree(instr); return NULL;}
    const char* sep_pos = curr_pos;
    curr_pos++;

    BinTreeSkipSpaces(&curr_pos);
    if (*curr_pos == '\0') return instr;

    bin_tree_node_t* next_statems = GetStatements();
    if (next_statems == NULL) {BinTreeRemoveSubtree(instr); return NULL;}

    bin_tree_node_t* seq_node = MakeNode(sep_pos, sep_pos + 1, instr, next_statems);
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
    BinTreeSkipSpaces(&curr_pos);
    const char* op = curr_pos;
    while ('0' <= *curr_pos && *curr_pos <= '9')
        curr_pos++;
    if (curr_pos == op) return NULL;
    return MakeNode(op, curr_pos, NULL, NULL);
}

static bin_tree_node_t* GetAssigment()
{
    bin_tree_node_t* var = GetId();
    if (var == NULL) return NULL;
    BinTreeSkipSpaces(&curr_pos);
    if (*curr_pos == '=')
    {
        const char* op = curr_pos;
        curr_pos++;
        bin_tree_node_t* val = GetExpression();
        if (val == NULL) return NULL;
        BinTreeSkipSpaces(&curr_pos);
        return MakeNode(op, op + 1, var, val);
    }
    BinTreeRemoveSubtree(var);
    return NULL;
}

static bin_tree_node_t* GetExpression()
{
    bin_tree_node_t* val = GetTerm();
    if (val == NULL) return NULL;
    BinTreeSkipSpaces(&curr_pos);
    while (*curr_pos == '+' || *curr_pos == '-')
    {
        const char* op = curr_pos;
        curr_pos++;
        bin_tree_node_t* val_next = GetTerm();
        if (val_next == NULL) {BinTreeRemoveSubtree(val); return NULL;}
        val = MakeNode(op, op + 1, val, val_next);

        BinTreeSkipSpaces(&curr_pos);
    }
    return val;
}

static bin_tree_node_t* GetTerm()
{
    bin_tree_node_t* val = GetPower();
    if (val == NULL) return NULL;
    BinTreeSkipSpaces(&curr_pos);
    while (*curr_pos == '*' || *curr_pos == '/')
    {
        const char* op = curr_pos;
        curr_pos++;
        bin_tree_node_t* val_next = GetPower();
        if (val_next == NULL) {BinTreeRemoveSubtree(val); return NULL;}
        val = MakeNode(op, op + 1, val, val_next);
        BinTreeSkipSpaces(&curr_pos);
    }
    return val;
}

static bin_tree_node_t* GetPrimary()
{
    BinTreeSkipSpaces(&curr_pos);
    bin_tree_node_t* val = 0;
    if (*curr_pos == '(')
    {
        curr_pos++;
        val = GetExpression();
        if (val == NULL) return NULL;
        BinTreeSkipSpaces(&curr_pos);
        if (*curr_pos != ')') {BinTreeRemoveSubtree(val); return NULL;}
        curr_pos++;
        return val;
    }
    else if (('a' <= *curr_pos && *curr_pos <= 'z'))
        return GetId();

    else return GetNumber();
}

static bin_tree_node_t* GetPower()
{
    BinTreeSkipSpaces(&curr_pos);
    bin_tree_node_t* val = GetPrimary();
    if (val == NULL) return NULL;
    BinTreeSkipSpaces(&curr_pos);
    if (*curr_pos == '^')
    {
        const char* op = curr_pos;
        curr_pos++;
        bin_tree_node_t* val_next = GetPower();
        if (val_next == NULL) {BinTreeRemoveSubtree(val); return NULL;}
        val = MakeNode(op, op + 1, val, val_next);
        BinTreeSkipSpaces(&curr_pos);
    }
    return val;
}

static bin_tree_node_t* GetId()
{
    BinTreeSkipSpaces(&curr_pos);
    const char* start_pos = curr_pos;

    while (('a' <= *curr_pos && *curr_pos <= 'z') ||
           ('0' <= *curr_pos && *curr_pos <= '9')) curr_pos++;

    const char* end_pos = curr_pos;
    if (start_pos == end_pos) return NULL;

    BinTreeSkipSpaces(&curr_pos);

    if (*curr_pos == '_')
    {
        curr_pos++;
        bin_tree_node_t* base = GetPrimary();
        if (base == NULL) return NULL;

        BinTreeSkipSpaces(&curr_pos);
        if (*curr_pos != '(') { BinTreeRemoveSubtree(base); return NULL; }
        curr_pos++;

        bin_tree_node_t* arg = GetExpression();
        if (arg == NULL) {BinTreeRemoveSubtree(base); return NULL;}

        BinTreeSkipSpaces(&curr_pos);
        if (*curr_pos != ')')
        {
            BinTreeRemoveSubtree(base);
            BinTreeRemoveSubtree(arg);
            return NULL;
        }
        curr_pos++;

        return MakeNode(start_pos, end_pos, base, arg);
    }

    if (*curr_pos == '(')
    {
        curr_pos++;
        bin_tree_node_t* arg = GetExpression();
        if (arg == NULL) return NULL;
        BinTreeSkipSpaces(&curr_pos);
        if (*curr_pos != ')') {BinTreeRemoveSubtree(arg); return NULL;}
        curr_pos++;
        return MakeNode(start_pos, end_pos, arg, NULL);
    }
    return MakeNode(start_pos, end_pos, NULL, NULL);

}


static bin_tree_node_t* MakeNode(const char* start_pos, const char* end_pos,
                                 bin_tree_node_t* left, bin_tree_node_t* right)
{
    bin_tree_elem_t elem = {};
    DifferType type = {};
    if (start_pos == NULL) return NULL;
    if (end_pos == NULL) return NULL;
    if (BinTreeParseNode(start_pos, end_pos, &elem, &type) != BIN_TREE_ERR_OK) return NULL;

    bin_tree_node_t* node = BinTreeCreateNode(elem, type, NULL, left, right);
    if (node == NULL) return NULL;

    if (left != NULL)  left->parent = node;
    if (right != NULL) right->parent = node;

    return node;
}
