#ifndef BINARY_TREE_H
#define BINARY_TREE_H
#include "common.h"
#include <math.h>

#define VERIFY_ERROR(err) do {if (err != BIN_TREE_ERR_OK) return err;} while(0)

#define VERIFY_NULL_POINTER(pointer) do                    \
{                                                          \
    if (pointer == NULL) return BIN_TREE_ERR_NULL_POINTER; \
} while(0)

static const char INSTR_SEPARATOR = ';';


enum OP_FIXITY
{
    POISON_FIX,
    PREFIX,
    INFIX
};


static double AddFunc(double a, double b)  {return a + b;}
static double SubFunc(double a, double b)  {return a - b;}
static double MulFunc(double a, double b)  {return a * b;}
static double DivFunc(double a, double b)  {return a / b;}
static double SqrtFunc(double a, double b) {(void)b; return sqrt(a);}

enum DUMP_FILE_TYPE
{
    POISON_FILE = -1,
    LISP_FILE = 0,
    DOT_FILE,
    NUM_OF_FILE_TYPES
};

struct op_info
{
    OP_CODE op_code;
    double (*calc_func)(double a, double b);
    const char* lisp_name;
    unsigned int num_of_args;
    unsigned int priority;
    OP_FIXITY fixity;
};

static const op_info op_table[] =
{
    [OP_ADD]  = {OP_ADD,  AddFunc,  "+",      2, 1, INFIX},
    [OP_SUB]  = {OP_SUB,  SubFunc,  "-",      2, 1, INFIX},
    [OP_MUL]  = {OP_MUL,  MulFunc,  "*",      2, 2, INFIX},
    [OP_DIV]  = {OP_DIV,  DivFunc,  "/",      2, 2, INFIX},
    [OP_SQRT] = {OP_SQRT, SqrtFunc, "sqrt",   1, 3, PREFIX},
    [OP_AS]   = {OP_AS,   NULL,     "=",      2, 4, INFIX},
    [OP_EQ]   = {OP_EQ,   NULL,     "==",     2, 4, INFIX},
    [OP_NEQ]  = {OP_NEQ,  NULL,     "!=",     2, 4, INFIX},
    [OP_LT]   = {OP_LT,   NULL,     "\\<",    2, 4, INFIX},
    [OP_GT]   = {OP_GT,   NULL,     "\\>",    2, 4, INFIX},
    [OP_LEQ]  = {OP_LEQ,  NULL,     "\\<=",   2, 4, INFIX},
    [OP_GEQ]  = {OP_GEQ,  NULL,     "\\>=",   2, 4, INFIX},
    [OP_IF]   = {OP_IF,   NULL,     "if",     2, 4, INFIX},
    [OP_ELSE] = {OP_ELSE, NULL,     "else",   2, 4, INFIX},
    [OP_OUT]  = {OP_OUT,  NULL,     "print",  1, 4, PREFIX},
    [OP_SEQ]  = {OP_SEQ,  NULL,     ";",      2, 4, INFIX}
};
static const size_t OP_TABLE_SIZE = sizeof(op_table) / sizeof(op_table[0]);

struct var_info_t
{
    const char* name;
    unsigned int len;
};

union bin_tree_elem_t
{
    double num;
    var_info_t var_info;
    OP_CODE operand;
};

enum NodeType
{
    POISON_TYPE = -1,
    NUM = 0,
    VAR,
    OPERAND
};

static const char* BIN_TREE_ELEM_SPEC[] =
{
    [NUM] = "%lg",
    [VAR] = "%.*s",
    [OPERAND] = "%s"
};

enum BinTreeErrors
{
    BIN_TREE_ERR_OK = 0,
    BIN_TREE_ERR_NULL_POINTER,
    BIN_TREE_ERR_NODE_NULL_POINTER,
    BIN_TREE_ERR_LEFT_NULL_POINTER,
    BIN_TREE_ERR_RIGHT_NULL_POINTER,
    BIN_TREE_ERR_PARENT_NULL_POINTER,
    BIN_TREE_ERR_LENGTH_TOO_BIG,

    BIN_TREE_ERR_NODE_CALLOC_ERROR,
    BIN_TREE_ERR_LEFT_CALLOC_ERROR,
    BIN_TREE_ERR_RIGHT_CALLOC_ERROR,

    BIN_TREE_ERR_GOT_POISON,
    BIN_TREE_ERR_FILE_NOT_OPENED,
    BIN_TREE_ERR_DUPLICATE_ELEM,
    BIN_TREE_ERR_WRONG_NUM_OF_NODES,
    ERR_CANT_GET_SIZE_OF_FILE,
    ERR_CANT_GET_INFO_OF_FILE,
    BIN_TREE_SYNTAX_ERR,

    BIN_TREE_ALLOC_ERR
};

struct bin_tree_node_t
{
    NodeType type;
    bin_tree_elem_t data;
    bin_tree_node_t* left;
    bin_tree_node_t* right;
    bin_tree_node_t* parent;
};

struct bin_tree_t
{
    bin_tree_node_t* root;
    unsigned int num_of_nodes;
    int (*bin_tree_comparator)(bin_tree_elem_t, bin_tree_elem_t);
};

const int MAX_CAPACITY = 800;
const int LEN_OF_POINTER_NAME = 32;
const int LEN_OF_DATA_STR = 16;
const double POISON = 0xBEDA;
const int LEN_OF_COMMAND = 128;
const int NUM_OF_NODES_TO_NEW_LINE = 10;

BinTreeErrors BinTreeInit(bin_tree_t* tree);
BinTreeErrors BinTreeRemove(bin_tree_t* tree);
void          BinTreeRemoveSubtree(bin_tree_node_t* node);
unsigned int  BinTreeCountNodes(bin_tree_node_t* node);
BinTreeErrors BinTreeVerify(bin_tree_t* tree);
BinTreeErrors BinTreeLispDumpTree(bin_tree_t* tree, const char* lisp_filename);
BinTreeErrors BinTreeGraphDumpTree(bin_tree_t* tree, const char* dot_filename);
BinTreeErrors BinTreeGetTreeFromFile(bin_tree_t* tree, const char* lisp_filename);
BinTreeErrors BinTreeAllocateNode(bin_tree_node_t** node, bin_tree_elem_t elem,
                                    NodeType type, bin_tree_node_t* parent);
bin_tree_node_t* BinTreeCreateNode(bin_tree_elem_t elem, NodeType type, bin_tree_node_t* parent,
                                    bin_tree_node_t* left, bin_tree_node_t* right);
BinTreeErrors  BinTreeParseNode(const char* data_start, const char* data_end,
                                       bin_tree_elem_t* elem, NodeType* elem_type);
void BinTreeSkipSpaces(const char** curr_pos);

BinTreeErrors BinTreeGetTreeFromFileRecDown(bin_tree_t* tree, const char* math_filename);

#endif
