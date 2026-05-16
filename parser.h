#ifndef PARSER_H
#define PARSER_H

#include "globals.h"
#include "code.h"

typedef struct {
    int  mode;                       /* MODE_* */
    int  reg;                        /* register number (MODE_REGISTER) */
    int  imm_val;                    /* immediate value (MODE_IMMEDIATE) */
    char symbol[MAX_LABEL_LEN + 1]; /* symbol name (MODE_DIRECT / MODE_RELATIVE) */
} Operand;

typedef struct {
    /* 0=empty/comment, 1=directive, 2=instruction */
    int kind;

    char label[MAX_LABEL_LEN + 1]; /* "" if no label defined on this line */

    /* Directive fields */
    int  dir_type;
    int  data_vals[MAX_MEMORY];
    int  data_cnt;
    char str_val[MAX_LINE_LEN];
    char dir_sym[MAX_LABEL_LEN + 1]; /* for .entry / .extern */

    /* Instruction fields */
    const InstrInfo *instr;
    Operand          ops[2]; /* ops[0]=src for 2-op, ops[0]=dst for 1-op */
} ParsedLine;

/* Parse one source line into *out. Returns 1 on success, 0 on error. */
int parse_line(char *buf, ParsedLine *out, const char *file, int lineno);

/* Parse a single operand token into *op. Returns 1 on success. */
int parse_operand(char *tok, Operand *op, const char *file, int lineno);

/* Calculate number of machine words used by an instruction. */
int instr_word_count(const InstrInfo *instr, const Operand *ops);

#endif /* PARSER_H */
