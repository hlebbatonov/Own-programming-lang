#ifndef ASM_TRANSLATOR_H
#define ASM_TRANSLATOR_H
#include "common.h"
#include "binary_tree.h"

BinTreeErrors AsmTranslateTree(bin_tree_t* tree, const char* asm_filename);
#endif
