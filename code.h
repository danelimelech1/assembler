#ifndef CODE_H
#define CODE_H

#include "globals.h"

typedef struct {
    unsigned int words[MAX_MEMORY]; /* code segment (index = addr - INITIAL_IC) */
    int ic;                          /* current instruction counter */
    unsigned int data[MAX_MEMORY];  /* data segment */
    int dc;                          /* data counter */
} Memory;

void         mem_init(Memory *m);
void         mem_add_code(Memory *m, unsigned int word);
void         mem_set_code(Memory *m, int addr, unsigned int word);
unsigned int mem_get_code(Memory *m, int addr);
void         mem_add_data(Memory *m, int value);

/* Instruction word encoding */
unsigned int encode_first(int opcode, int funct,
                           int src_mode, int src_reg,
                           int dst_mode, int dst_reg);
unsigned int encode_imm(int value);
unsigned int encode_direct(int addr, int is_ext);
unsigned int encode_relative(int dist);

/* Instruction table entry */
typedef struct {
    const char *name;
    int opcode;
    int funct;
    int nops;       /* 0, 1, or 2 */
    int src_mask;   /* bitmask of valid src addressing modes */
    int dst_mask;   /* bitmask of valid dst addressing modes */
} InstrInfo;

const InstrInfo *find_instr(const char *name);

#endif /* CODE_H */
