#include <stdio.h>
#include <string.h>
#include "globals.h"
#include "utils.h"
#include "symbol_table.h"
#include "code.h"
#include "parser.h"
#include "first_pass.h"

int first_pass(const char *filename, SymbolTable *st, Memory *mem) {
    FILE       *fp;
    char        buf[MAX_LINE_LEN + 2];
    int         lineno = 0;
    int         icf;
    ParsedLine  line;
    int         i;

    fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: cannot open file '%s'\n", filename);
        g_has_errors = 1;
        return FAILURE;
    }

    mem_init(mem);

    while (fgets(buf, (int)sizeof(buf), fp)) {
        lineno++;

        /* Check line length */
        if (strlen(buf) > MAX_LINE_LEN) {
            report_error(filename, lineno, "line too long (max 80 characters)");
            /* consume rest of overly long line */
            while (strlen(buf) == MAX_LINE_LEN + 1 && buf[MAX_LINE_LEN] != '\n') {
                if (!fgets(buf, (int)sizeof(buf), fp)) break;
            }
            continue;
        }

        if (!parse_line(buf, &line, filename, lineno))
            continue;

        if (line.kind == 0)
            continue;

        /* ---- Directive ---- */
        if (line.kind == 1) {
            if (line.dir_type == DIR_DATA) {
                /* Store label if present */
                if (line.label[0]) {
                    if (st_insert(st, line.label, mem->dc, ATTR_DATA) != SUCCESS)
                        report_errorf(filename, lineno, "duplicate symbol: %s", line.label);
                }
                for (i = 0; i < line.data_cnt; i++)
                    mem_add_data(mem, line.data_vals[i]);
            } else if (line.dir_type == DIR_STRING) {
                if (line.label[0]) {
                    if (st_insert(st, line.label, mem->dc, ATTR_DATA) != SUCCESS)
                        report_errorf(filename, lineno, "duplicate symbol: %s", line.label);
                }
                /* Encode each character as ASCII value */
                for (i = 0; line.str_val[i]; i++)
                    mem_add_data(mem, (int)(unsigned char)line.str_val[i]);
                mem_add_data(mem, 0); /* null terminator */
            } else if (line.dir_type == DIR_ENTRY) {
                /* Will be processed in second pass */
            } else if (line.dir_type == DIR_EXTERN) {
                /* Add external symbol with value 0 */
                if (st_lookup(st, line.dir_sym) == NULL) {
                    st_insert(st, line.dir_sym, 0, ATTR_EXTERN);
                }
            }
            continue;
        }

        /* ---- Instruction ---- */
        if (line.kind == 2) {
            const InstrInfo *instr = line.instr;
            Operand *ops = line.ops;
            int      wcount;
            int      src_reg = 0, dst_reg = 0;
            int      src_mode = 0, dst_mode = 0;
            unsigned int first_word;

            /* Register label */
            if (line.label[0]) {
                if (st_insert(st, line.label, mem->ic, ATTR_CODE) != SUCCESS)
                    report_errorf(filename, lineno, "duplicate symbol: %s", line.label);
            }

            /* Calculate instruction length */
            wcount = instr_word_count(instr, ops);

            /* Determine src/dst modes and registers */
            if (instr->nops == 2) {
                src_mode = ops[0].mode;
                src_reg  = (src_mode == MODE_REGISTER) ? ops[0].reg : 0;
                dst_mode = ops[1].mode;
                dst_reg  = (dst_mode == MODE_REGISTER) ? ops[1].reg : 0;
            } else if (instr->nops == 1) {
                dst_mode = ops[0].mode;
                dst_reg  = (dst_mode == MODE_REGISTER) ? ops[0].reg : 0;
            }

            /* Encode and store first word */
            first_word = encode_first(instr->opcode, instr->funct,
                                      src_mode, src_reg,
                                      dst_mode, dst_reg);
            mem_add_code(mem, first_word);

            /* Reserve space for extra words (filled in second pass) */
            if (instr->nops == 2) {
                if (ops[0].mode == MODE_IMMEDIATE) {
                    mem_add_code(mem, encode_imm(ops[0].imm_val));
                } else if (ops[0].mode != MODE_REGISTER) {
                    mem_add_code(mem, 0); /* placeholder */
                }

                if (ops[1].mode == MODE_IMMEDIATE) {
                    mem_add_code(mem, encode_imm(ops[1].imm_val));
                } else if (ops[1].mode != MODE_REGISTER) {
                    mem_add_code(mem, 0); /* placeholder */
                }
            } else if (instr->nops == 1) {
                if (ops[0].mode == MODE_IMMEDIATE) {
                    mem_add_code(mem, encode_imm(ops[0].imm_val));
                } else if (ops[0].mode != MODE_REGISTER) {
                    mem_add_code(mem, 0); /* placeholder */
                }
            }

            (void)wcount; /* already advanced ic via mem_add_code */
        }
    }

    fclose(fp);

    /* Step 19: update data symbols by adding ICF */
    icf = mem->ic; /* final IC value */
    st_update_data(st, icf);

    return g_has_errors ? FAILURE : SUCCESS;
}
