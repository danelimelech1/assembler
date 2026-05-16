#include <string.h>
#include "globals.h"
#include "code.h"

void mem_init(Memory *m) {
    memset(m->words, 0, sizeof(m->words));
    m->ic = INITIAL_IC;
    memset(m->data, 0, sizeof(m->data));
    m->dc = 0;
}

void mem_add_code(Memory *m, unsigned int word) {
    m->words[m->ic - INITIAL_IC] = word & 0xFFFFFF;
    m->ic++;
}

void mem_set_code(Memory *m, int addr, unsigned int word) {
    m->words[addr - INITIAL_IC] = word & 0xFFFFFF;
}

unsigned int mem_get_code(Memory *m, int addr) {
    return m->words[addr - INITIAL_IC];
}

void mem_add_data(Memory *m, int value) {
    m->data[m->dc++] = (unsigned int)value & 0xFFFFFF;
}

unsigned int encode_first(int opcode, int funct,
                           int src_mode, int src_reg,
                           int dst_mode, int dst_reg) {
    unsigned int w = 0;
    w |= ((unsigned int)opcode   << 18);
    w |= ((unsigned int)src_mode << 16);
    w |= ((unsigned int)src_reg  << 13);
    w |= ((unsigned int)dst_mode << 11);
    w |= ((unsigned int)dst_reg  <<  8);
    w |= ((unsigned int)funct    <<  3);
    w |= ARE_A;
    return w & 0xFFFFFF;
}

unsigned int encode_imm(int value) {
    return (((unsigned int)value << 3) & 0xFFFFFF) | ARE_A;
}

unsigned int encode_direct(int addr, int is_ext) {
    unsigned int are = is_ext ? (unsigned int)ARE_E : (unsigned int)ARE_R;
    return (((unsigned int)addr << 3) & 0xFFFFFF) | are;
}

unsigned int encode_relative(int dist) {
    return (((unsigned int)dist << 3) & 0xFFFFFF) | ARE_A;
}

static const InstrInfo instrs[] = {
    {"mov",  0, 0, 2, MASK_IMMEDIATE|MASK_DIRECT|MASK_REGISTER,
                       MASK_DIRECT|MASK_REGISTER},
    {"cmp",  1, 0, 2, MASK_IMMEDIATE|MASK_DIRECT|MASK_REGISTER,
                       MASK_IMMEDIATE|MASK_DIRECT|MASK_REGISTER},
    {"add",  2, 1, 2, MASK_IMMEDIATE|MASK_DIRECT|MASK_REGISTER,
                       MASK_DIRECT|MASK_REGISTER},
    {"sub",  2, 2, 2, MASK_IMMEDIATE|MASK_DIRECT|MASK_REGISTER,
                       MASK_DIRECT|MASK_REGISTER},
    {"lea",  4, 0, 2, MASK_DIRECT,
                       MASK_DIRECT|MASK_REGISTER},
    {"clr",  5, 1, 1, 0, MASK_DIRECT|MASK_REGISTER},
    {"not",  5, 2, 1, 0, MASK_DIRECT|MASK_REGISTER},
    {"inc",  5, 3, 1, 0, MASK_DIRECT|MASK_REGISTER},
    {"dec",  5, 4, 1, 0, MASK_DIRECT|MASK_REGISTER},
    {"jmp",  9, 1, 1, 0, MASK_DIRECT|MASK_RELATIVE},
    {"bne",  9, 2, 1, 0, MASK_DIRECT|MASK_RELATIVE},
    {"jsr",  9, 3, 1, 0, MASK_DIRECT|MASK_RELATIVE},
    {"red", 12, 0, 1, 0, MASK_DIRECT|MASK_REGISTER},
    {"prn", 13, 0, 1, 0, MASK_IMMEDIATE|MASK_DIRECT|MASK_REGISTER},
    {"rts", 14, 0, 0, 0, 0},
    {"stop",15, 0, 0, 0, 0},
    {NULL,   0, 0, 0, 0, 0}
};

const InstrInfo *find_instr(const char *name) {
    int i;
    for (i = 0; instrs[i].name; i++)
        if (strcmp(instrs[i].name, name) == 0)
            return &instrs[i];
    return NULL;
}
