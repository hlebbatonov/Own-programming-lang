#include <stdio.h>
#include <stdlib.h>
#include "binary_tree.h"
#include "rec_down_reader.h"


BinTreeErrors    DiffTree(bin_tree_t* tree);
bin_tree_node_t* DiffNode(bin_tree_node_t* node);
bin_tree_node_t* CopyNode(bin_tree_node_t* node);
BinTreeErrors    SimplifyTree(bin_tree_t* tree);
bin_tree_node_t* SimplifyNodeNeutralElems(bin_tree_node_t* node, int* counter);
bin_tree_node_t* SimplifyNodeConstants(bin_tree_node_t* node, int* counter);
bin_tree_node_t* SimplifyAdd(bin_tree_node_t* node, int* counter);
bin_tree_node_t* SimplifySub(bin_tree_node_t* node, int* counter);
bin_tree_node_t* SimplifyMul(bin_tree_node_t* node, int* counter);
bin_tree_node_t* SimplifyDiv(bin_tree_node_t* node, int* counter);
bin_tree_node_t* ReplaceWithLeft(bin_tree_node_t* node, int* counter);
bin_tree_node_t* ReplaceWithRight(bin_tree_node_t* node, int* counter);
bool             IsNodeNumEqual(bin_tree_node_t* node, double val);
bool             IsEqual(double a, double b);

#define NUM_(val)       BinTreeCreateNode(bin_tree_elem_t{.num = (double)(val)}, NUM, NULL, NULL, NULL)
#define VAR_(ch)        BinTreeCreateNode(bin_tree_elem_t{.var = (ch)}, VAR, NULL, NULL, NULL)
#define OP_(op, L, R)   BinTreeCreateNode(bin_tree_elem_t{.operand = (op)}, OPERAND, NULL, L, R)
#define ADD_(L, R)      OP_(OP_ADD, L, R)
#define SUB_(L, R)      OP_(OP_SUB, L, R)
#define MUL_(L, R)      OP_(OP_MUL, L, R)
#define DIV_(L, R)      OP_(OP_DIV, L, R)
#define POW_(L, R)      OP_(OP_POW, L, R)
#define LN_(L)          OP_(OP_LN,  L, NULL)
#define LOG_(L, R)      OP_(OP_LOG, L, R)
#define SIN_(L)         OP_(OP_SIN, L, NULL)
#define COS_(L)         OP_(OP_COS, L, NULL)
#define TAN_(L)         OP_(OP_TAN, L, NULL)
#define COT_(L)         OP_(OP_COT, L, NULL)
#define dL              DiffNode(node->left)
#define dR              DiffNode(node->right)
#define cL              CopyNode(node->left)
#define cR              CopyNode(node->right)

const double ACCURACY = 1e-7;

int main()
{
    bin_tree_t tree = {};

    BinTreeInit(&tree);

    fprintf(stderr, "%d\n", BinTreeGetTreeFromFileRecDown(&tree, "test.sgl"));
    BinTreeLispDumpTree(&tree, "test_out.txt");
    BinTreeLispDumpTree(&tree, "test_after_out.txt");
    //fprintf(stderr, "%d\n", SimplifyTree(&tree));
    BinTreeLispDumpTree(&tree, "test_after_out_simply.txt");
    BinTreeGraphDumpTree(&tree, "test_gr.txt");
    BinTreeRemove(&tree);
}
/*
BinTreeErrors DiffTree(bin_tree_t* tree)
{
    VERIFY_NULL_POINTER(tree);
    bin_tree_node_t* differed_root = DiffNode(tree->root);
    if (differed_root == NULL) return BIN_TREE_ALLOC_ERR;

    BinTreeRemoveSubtree(tree->root);
    tree->root = differed_root;
    tree->num_of_nodes = BinTreeCountNodes(tree->root);

    return BIN_TREE_ERR_OK;
}
*/
/*
bin_tree_node_t* DiffNode(bin_tree_node_t* node)
{
    if (node == NULL) return NULL;

    switch(node->type)
    {
        case NUM: return NUM_(0);
        case VAR: return NUM_(1);
        case OPERAND:
        {
            switch(node->data.operand)
            {
                case OP_ADD: return ADD_(dL, dR);
                case OP_SUB: return SUB_(dL, dR);
                case OP_MUL: return ADD_(MUL_(dL, cR), MUL_(cL, dR));
                case OP_DIV: return DIV_(SUB_(MUL_(dL, cR), MUL_(cL, dR)), POW_(cR, NUM_(2)));

                case OP_POW:
                    if (node->right != NULL && node->right->type == NUM)
                    {
                        double n = node->right->data.num;
                        return MUL_(MUL_(NUM_(n), POW_(cL, NUM_(n - 1))), dL);
                    }
                    else if (node->left->type == NUM)
                        return MUL_(MUL_(POW_(cL, cR), LN_(cL)), dR);
                    else if (node->left->type == VAR)
                        return MUL_(POW_(cL, cR), ADD_(MUL_(dR, LN_(cL)), DIV_(MUL_(cR, dL), cL)));
                    return NULL;

                case OP_POISON: default: return NULL;
            }
        }
        case POISON_TYPE: default: return NULL;
    }
}*/

bin_tree_node_t* CopyNode(bin_tree_node_t* node)
{
    if (node == NULL) return NULL;

    return BinTreeCreateNode(node->data, node->type, NULL, CopyNode(node->left), CopyNode(node->right));
}

BinTreeErrors SimplifyTree(bin_tree_t* tree)
{
    VERIFY_NULL_POINTER(tree);
    int counter = 0;
    do
    {
        counter = 0;
        tree->root = SimplifyNodeConstants(tree->root, &counter);
        tree->num_of_nodes = BinTreeCountNodes(tree->root);
        tree->root = SimplifyNodeNeutralElems(tree->root, &counter);
        tree->num_of_nodes = BinTreeCountNodes(tree->root);
    } while(counter > 0);
    return BIN_TREE_ERR_OK;
}

bin_tree_node_t* SimplifyNodeNeutralElems(bin_tree_node_t* node, int* counter)
{
    if (node == NULL) return NULL;

    node->left  = SimplifyNodeNeutralElems(node->left,  counter);
    node->right = SimplifyNodeNeutralElems(node->right, counter);

    if (node->type == OPERAND && node->left != NULL && node->right != NULL)
    {
        switch (node->data.operand)
        {
            case OP_ADD: return SimplifyAdd(node, counter);
            case OP_SUB: return SimplifySub(node, counter);
            case OP_MUL: return SimplifyMul(node, counter);
            case OP_DIV: return SimplifyDiv(node, counter);
            default: return node;
        }
    }
    return node;
}

bin_tree_node_t* SimplifyAdd(bin_tree_node_t* node, int* counter)
{
    if (IsNodeNumEqual(node->left, 0)) return ReplaceWithRight(node, counter);
    if (IsNodeNumEqual(node->right, 0)) return ReplaceWithLeft(node, counter);
    return node;
}

bin_tree_node_t* SimplifySub(bin_tree_node_t* node, int* counter)
{
    if (IsNodeNumEqual(node->right, 0)) return ReplaceWithLeft(node, counter);
    return node;
}

bin_tree_node_t* SimplifyMul(bin_tree_node_t* node, int* counter)
{
    if (IsNodeNumEqual(node->left, 1)) return ReplaceWithRight(node, counter);
    if (IsNodeNumEqual(node->right, 1)) return ReplaceWithLeft(node, counter);
    if (IsNodeNumEqual(node->right, 0) || IsNodeNumEqual(node->left, 0))
    {
        BinTreeRemoveSubtree(node->left);
        BinTreeRemoveSubtree(node->right);
        node->left  = NULL;
        node->right = NULL;
        node->type  = NUM;
        node->data.num = 0;
        (*counter)++;
        return node;
    }
    return node;
}

bin_tree_node_t* SimplifyDiv(bin_tree_node_t* node, int* counter)
{
    if (IsNodeNumEqual(node->right, 1)) return ReplaceWithLeft(node, counter);
    return node;
}

bool IsNodeNumEqual(bin_tree_node_t* node, double val)
{
    return node != NULL && node->type == NUM && IsEqual(node->data.num, val);
}

bin_tree_node_t* ReplaceWithLeft(bin_tree_node_t* node, int* counter)
{
    if (node->left == NULL) return node;
    bin_tree_node_t* left = node->left;
    left->parent = node->parent;
    node->left = NULL;
    BinTreeRemoveSubtree(node);
    (*counter)++;
    return left;
}

bin_tree_node_t* ReplaceWithRight(bin_tree_node_t* node, int* counter)
{
    if (node->left == NULL) return node;
    bin_tree_node_t* right = node->right;
    right->parent = node->parent;
    node->right = NULL;
    BinTreeRemoveSubtree(node);
    (*counter)++;
    return right;
}

bin_tree_node_t* SimplifyNodeConstants(bin_tree_node_t* node, int* counter)
{
    if (node == NULL) return NULL;

    node->left  = SimplifyNodeConstants(node->left,  counter);
    node->right = SimplifyNodeConstants(node->right, counter);

    if (node->type == OPERAND && (node->data.operand == OP_ADD || node->data.operand == OP_SUB ||
        node->data.operand == OP_MUL || node->data.operand == OP_DIV))
    {
        if (node->left != NULL && node->right != NULL && node->left->type == NUM && node->right->type == NUM)
        {
            node->data.num = op_table[node->data.operand].calc_func(node->left->data.num,
                                                                    node->right->data.num);
            node->type = NUM;
            BinTreeRemoveSubtree(node->left);
            BinTreeRemoveSubtree(node->right);
            node->left  = NULL;
            node->right = NULL;
            (*counter)++;
            return node;
        }
    }
    return node;
}

bool IsEqual(double a, double b)
{
    return (-ACCURACY < a - b && a - b < ACCURACY);
}

#undef NUM_
#undef OP_
#undef ADD_
#undef SUB_
#undef MUL_
#undef DIV_
#undef POW_
#undef dL
#undef dR
#undef cL
#undef cR
