#define VERIFY_ERROR(err) do {if (err != BIN_TREE_ERR_OK) return err;} while(0)

#define VERIFY_NULL_POINTER(pointer) do                    \
{                                                          \
    if (pointer == NULL) return BIN_TREE_ERR_NULL_POINTER; \
} while(0)

static const char INSTR_SEPARATOR = ';';

enum OP_CODE
{
    OP_POISON = -1,
    OP_ADD = 0,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_POW,
    OP_IF,
    OP_ELSE,
    OP_AS,

    OP_SEQ
};

enum OP_FIXITY
{
    POISON_FIX,
    PREFIX,
    INFIX
};


static double AddFunc(double a, double b) {return a + b;}
static double SubFunc(double a, double b) {return a - b;}
static double MulFunc(double a, double b) {return a * b;}
static double DivFunc(double a, double b) {return a / b;}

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
//TODO: AsFunc, IfFunc
static const op_info op_table[] =
{
    [OP_ADD]  = {OP_ADD,  AddFunc, "+",    2, 1, INFIX},
    [OP_SUB]  = {OP_SUB,  SubFunc, "-",    2, 1, INFIX},
    [OP_MUL]  = {OP_MUL,  MulFunc, "*",    2, 2, INFIX},
    [OP_DIV]  = {OP_DIV,  DivFunc, "/",    2, 2, INFIX},
    [OP_POW]  = {OP_POW,  NULL,    "^",    2, 3, INFIX},
    [OP_AS]   = {OP_AS,   NULL,    "=",    2, 4, INFIX},
    [OP_IF]   = {OP_IF,   NULL,    "if",   2, 4, INFIX},
    [OP_ELSE] = {OP_ELSE, NULL,    "else", 2, 4, INFIX},
    [OP_SEQ]  = {OP_SEQ,  NULL,    ";",    2, 4, INFIX}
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

enum DifferType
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
    DifferType type;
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
                                    DifferType type, bin_tree_node_t* parent);
bin_tree_node_t* BinTreeCreateNode(bin_tree_elem_t elem, DifferType type, bin_tree_node_t* parent,
                                    bin_tree_node_t* left, bin_tree_node_t* right);
BinTreeErrors  BinTreeParseNode(const char* data_start, const char* data_end,
                                       bin_tree_elem_t* elem, DifferType* elem_type);
void BinTreeSkipSpaces(const char** curr_pos);

BinTreeErrors BinTreeGetTreeFromFileRecDown(bin_tree_t* tree, const char* math_filename);
