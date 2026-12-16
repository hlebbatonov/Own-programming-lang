#include "asm_translator.h"
#include <string.h>
#include <stdio.h>
#include <errno.h>

static const size_t VAR_TABLE_SIZE = 256;
static var_info_t VAR_TABLE[VAR_TABLE_SIZE] = {};
static size_t curr_num_of_vars = 0;

#define NOP(file) fprintf((file), "PUSH 0\nMPUSH [254]\n")

void AsmTranslateNode(bin_tree_node_t* node, FILE* asm_file, size_t* label_counter);

static size_t GetVarAddr(const char* var_name, unsigned int var_len)
{
    for (size_t i = 0; i < curr_num_of_vars; i++)
    {
        if (VAR_TABLE[i].len == var_len && strncmp(VAR_TABLE[i].name, var_name, var_len) == 0)
            return i;
    }

    VAR_TABLE[curr_num_of_vars] = {var_name, var_len};
    return curr_num_of_vars++;
}

BinTreeErrors AsmTranslateTree(bin_tree_t* tree, const char* asm_filename)
{
    if (tree == NULL)
    {
        fprintf(stderr, "Error: got NULL tree pointer\n");
        return BIN_TREE_ERR_NULL_POINTER;
    }

    if (asm_filename == NULL)
    {
        fprintf(stderr, "Error: program filename crashed\n");
        return BIN_TREE_ERR_FILE_NOT_OPENED;
    }

    FILE* asm_file = fopen(asm_filename, "w");
    if (asm_file == NULL)
    {
        fprintf(stderr, "Error: cannot open file <%s>: %s\n", asm_filename, strerror(errno));
        return BIN_TREE_ERR_FILE_NOT_OPENED;
    }
    size_t label_counter = 0;
    AsmTranslateNode(tree->root, asm_file, &label_counter);
    fprintf(asm_file, "HLT\n");
    fclose(asm_file);
    return BIN_TREE_ERR_OK;
}

void AsmTranslateNode(bin_tree_node_t* node, FILE* asm_file, size_t* label_counter)
{
    if (node == NULL) return;

    switch(node->type)
    {
        case NUM:
            fprintf(asm_file, "PUSH %lg\n", node->data.num);
            break;

        case VAR:
        {
            size_t var_addr = GetVarAddr(node->data.var_info.name, node->data.var_info.len);
            fprintf(asm_file, "MPOP [%llu]\n", var_addr);
            break;
        }
        case OPERAND:
            if (node->data.operand == OP_SEQ)
            {
                AsmTranslateNode(node->left, asm_file, label_counter);
                AsmTranslateNode(node->right, asm_file, label_counter);
            }
            else if (node->data.operand == OP_AS)
            {
                AsmTranslateNode(node->right, asm_file, label_counter);
                size_t addr = GetVarAddr(node->left->data.var_info.name,
                                      node->left->data.var_info.len);
                fprintf(asm_file, "MPUSH [%llu]\n", addr);
            }
            else if (node->data.operand == OP_SQRT)
            {
                AsmTranslateNode(node->left, asm_file, label_counter);
                fprintf(asm_file, "SQRT\n");
            }
            else if (node->data.operand == OP_IF)
            {
                size_t curr_label_counter = (*label_counter)++;
                AsmTranslateNode(node->left->left, asm_file, label_counter);
                AsmTranslateNode(node->left->right, asm_file, label_counter);
                switch (node->left->data.operand)
                {
                    case OP_EQ:  fprintf(asm_file, "JNE else_%llu\n", curr_label_counter); break;
                    case OP_NEQ: fprintf(asm_file, "JE else_%llu\n",  curr_label_counter); break;
                    case OP_LT:  fprintf(asm_file, "JAE else_%llu\n", curr_label_counter); break;
                    case OP_GT:  fprintf(asm_file, "JBE else_%llu\n", curr_label_counter); break;
                    case OP_LEQ: fprintf(asm_file, "JA else_%llu\n",  curr_label_counter); break;
                    case OP_GEQ: fprintf(asm_file, "JB else_%llu\n",  curr_label_counter); break;
                    default: break;
                }
                if (node->right != NULL && node->right->type == OPERAND && node->right->data.operand == OP_ELSE)
                {
                    AsmTranslateNode(node->right->left, asm_file, label_counter);
                    fprintf(asm_file, "JMP end_if_%llu\n", curr_label_counter);
                    fprintf(asm_file, ":else_%llu\n", curr_label_counter);
                    AsmTranslateNode(node->right->right, asm_file, label_counter);
                    NOP(asm_file);
                    fprintf(asm_file, ":end_if_%llu\n", curr_label_counter);
                }
                else
                {
                    AsmTranslateNode(node->right, asm_file, label_counter);
                    NOP(asm_file);
                    fprintf(asm_file, ":else_%llu\n", curr_label_counter);
                }
            }
            else if (node->data.operand == OP_OUT)
            {
                AsmTranslateNode(node->left, asm_file, label_counter);
                fprintf(asm_file, "OUT\n");
            }
            else
            {
                AsmTranslateNode(node->left, asm_file, label_counter);
                AsmTranslateNode(node->right, asm_file, label_counter);
                switch (node->data.operand)
                {
                    case OP_ADD: fprintf(asm_file, "ADD\n"); break;
                    case OP_SUB: fprintf(asm_file, "SUB\n"); break;
                    case OP_MUL: fprintf(asm_file, "MUL\n"); break;
                    case OP_DIV: fprintf(asm_file, "DIV\n"); break;
                    default: break;
                }
            }
            break;
        case POISON_TYPE: default: break;
    }
}

