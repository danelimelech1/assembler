#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "utils.h"
#include "code.h"
#include "parser.h"

/* ------------------------------------------------------------------ */
/* Operand parser                                                       */
/* ------------------------------------------------------------------ */

int parse_operand(char *tok, Operand *op, const char *file, int lineno) {
    int reg;
    int val;

    tok = skip_spaces(tok);
    trim_end(tok);

    if (!*tok) {
        report_error(file, lineno, "empty operand");
        return 0;
    }

    /* Immediate: #n */
    if (tok[0] == '#') {
        if (!parse_integer(tok + 1, &val)) {
            report_errorf(file, lineno, "invalid immediate value: %s", tok);
            return 0;
        }
        op->mode    = MODE_IMMEDIATE;
        op->imm_val = val;
        return 1;
    }

    /* Relative: &label */
    if (tok[0] == '&') {
        if (!is_valid_label(tok + 1)) {
            report_errorf(file, lineno, "invalid label in relative operand: %s", tok + 1);
            return 0;
        }
        op->mode = MODE_RELATIVE;
        strncpy(op->symbol, tok + 1, MAX_LABEL_LEN);
        op->symbol[MAX_LABEL_LEN] = '\0';
        return 1;
    }

    /* Register: r0-r7 */
    reg = parse_register(tok);
    if (reg >= 0) {
        op->mode = MODE_REGISTER;
        op->reg  = reg;
        return 1;
    }

    /* Direct: label */
    if (is_valid_label(tok)) {
        op->mode = MODE_DIRECT;
        strncpy(op->symbol, tok, MAX_LABEL_LEN);
        op->symbol[MAX_LABEL_LEN] = '\0';
        return 1;
    }

    report_errorf(file, lineno, "invalid operand: %s", tok);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Instruction word count                                               */
/* ------------------------------------------------------------------ */

int instr_word_count(const InstrInfo *instr, const Operand *ops) {
    int cnt = 1; /* always the first word */
    if (instr->nops == 0) return 1;

    if (instr->nops == 2) {
        if (ops[0].mode != MODE_REGISTER) cnt++;
    }
    /* destination (ops[nops-1]) */
    if (ops[instr->nops - 1].mode != MODE_REGISTER) cnt++;

    return cnt;
}

/* ------------------------------------------------------------------ */
/* Helper: split operands by comma                                      */
/* Returns number of tokens found (0, 1, or 2). Returns -1 on error.  */
/* ------------------------------------------------------------------ */
static int split_operands(char *s, char **tok, int max_tok,
                           const char *file, int lineno) {
    int n = 0;
    char *p = s;
    char *comma;

    p = skip_spaces(p);
    if (!*p) return 0;

    tok[n++] = p;

    while ((comma = strchr(p, ',')) != NULL) {
        if (n >= max_tok) {
            report_error(file, lineno, "too many operands");
            return -1;
        }
        *comma = '\0';
        p = comma + 1;
        p = skip_spaces(p);
        tok[n++] = p;
    }
    return n;
}

/* ------------------------------------------------------------------ */
/* .data directive parser                                               */
/* ------------------------------------------------------------------ */
static int parse_data_params(char *s, ParsedLine *out,
                              const char *file, int lineno) {
    char *p = s;
    char *comma;
    char token[64];
    int  val;
    int  n = 0;

    p = skip_spaces(p);
    if (!*p) {
        report_error(file, lineno, ".data requires at least one number");
        return 0;
    }

    while (*p) {
        /* find next token (up to comma or end) */
        comma = strchr(p, ',');
        if (comma) {
            int len = (int)(comma - p);
            if (len <= 0 || len >= (int)sizeof(token)) {
                report_error(file, lineno, "invalid .data parameter");
                return 0;
            }
            strncpy(token, p, (size_t)len);
            token[len] = '\0';
            trim_end(token);
            p = skip_spaces(comma + 1);
        } else {
            strncpy(token, p, sizeof(token) - 1);
            token[sizeof(token) - 1] = '\0';
            trim_end(token);
            p = p + strlen(p); /* advance to end */
        }

        if (!parse_integer(token, &val)) {
            report_errorf(file, lineno, "invalid integer in .data: %s", token);
            return 0;
        }
        out->data_vals[n++] = val;

        if (n >= MAX_MEMORY) {
            report_error(file, lineno, ".data too many values");
            return 0;
        }
    }

    out->data_cnt = n;
    return 1;
}

/* ------------------------------------------------------------------ */
/* .string directive parser                                             */
/* ------------------------------------------------------------------ */
static int parse_string_param(char *s, ParsedLine *out,
                               const char *file, int lineno) {
    char *p = skip_spaces(s);
    char *q;
    int   i;

    if (*p != '"') {
        report_error(file, lineno, ".string parameter must be a quoted string");
        return 0;
    }
    p++;
    q = strchr(p, '"');
    if (!q) {
        report_error(file, lineno, ".string missing closing quote");
        return 0;
    }
    i = (int)(q - p);
    if (i >= MAX_LINE_LEN) {
        report_error(file, lineno, ".string value too long");
        return 0;
    }
    strncpy(out->str_val, p, (size_t)i);
    out->str_val[i] = '\0';
    return 1;
}

/* ------------------------------------------------------------------ */
/* Main line parser                                                     */
/* ------------------------------------------------------------------ */
int parse_line(char *buf, ParsedLine *out, const char *file, int lineno) {
    char *p;
    char *colon;
    char  op_name[16];
    char *toks[2];
    int   n_toks;
    const InstrInfo *instr;

    /* Initialise output */
    memset(out, 0, sizeof(*out));
    out->kind = 0;

    /* Remove trailing newline / spaces */
    trim_end(buf);

    p = skip_spaces(buf);

    /* Empty or comment */
    if (!*p || *p == ';') {
        out->kind = 0;
        return 1;
    }

    /* ---- Detect and strip label ---- */
    colon = strchr(p, ':');
    if (colon) {
        int label_len = (int)(colon - p);
        char label_buf[MAX_LABEL_LEN + 2];

        if (label_len > MAX_LABEL_LEN) {
            report_error(file, lineno, "label too long");
            return 0;
        }
        strncpy(label_buf, p, (size_t)label_len);
        label_buf[label_len] = '\0';
        trim_end(label_buf);

        if (!is_valid_label(label_buf)) {
            report_errorf(file, lineno, "invalid label: %s", label_buf);
            return 0;
        }
        strncpy(out->label, label_buf, MAX_LABEL_LEN);
        out->label[MAX_LABEL_LEN] = '\0';
        p = skip_spaces(colon + 1);
    }

    if (!*p) {
        /* Line is only a label (valid but unusual) */
        out->kind = 0;
        return 1;
    }

    /* ---- Directive ---- */
    if (*p == '.') {
        char dir[16];
        char *rest;
        int   di;

        out->kind = 1;

        /* Extract directive name */
        for (di = 0; p[di] && !isspace((unsigned char)p[di]) && di < 15; di++)
            dir[di] = p[di];
        dir[di] = '\0';
        rest = skip_spaces(p + di);

        if (strcmp(dir, ".data") == 0) {
            out->dir_type = DIR_DATA;
            return parse_data_params(rest, out, file, lineno);
        }
        if (strcmp(dir, ".string") == 0) {
            out->dir_type = DIR_STRING;
            return parse_string_param(rest, out, file, lineno);
        }
        if (strcmp(dir, ".entry") == 0) {
            out->dir_type = DIR_ENTRY;
            rest = skip_spaces(rest);
            trim_end(rest);
            if (!is_valid_label(rest)) {
                report_errorf(file, lineno, "invalid symbol in .entry: %s", rest);
                return 0;
            }
            strncpy(out->dir_sym, rest, MAX_LABEL_LEN);
            out->dir_sym[MAX_LABEL_LEN] = '\0';
            return 1;
        }
        if (strcmp(dir, ".extern") == 0) {
            out->dir_type = DIR_EXTERN;
            rest = skip_spaces(rest);
            trim_end(rest);
            if (!is_valid_label(rest)) {
                report_errorf(file, lineno, "invalid symbol in .extern: %s", rest);
                return 0;
            }
            strncpy(out->dir_sym, rest, MAX_LABEL_LEN);
            out->dir_sym[MAX_LABEL_LEN] = '\0';
            return 1;
        }
        report_errorf(file, lineno, "unknown directive: %s", dir);
        return 0;
    }

    /* ---- Instruction ---- */
    out->kind = 2;
    {
        int ni;
        for (ni = 0; p[ni] && !isspace((unsigned char)p[ni]) && ni < 15; ni++)
            op_name[ni] = p[ni];
        op_name[ni] = '\0';
        p = skip_spaces(p + ni);
    }

    instr = find_instr(op_name);
    if (!instr) {
        report_errorf(file, lineno, "unknown instruction: %s", op_name);
        return 0;
    }
    out->instr = instr;

    /* Parse operands */
    if (instr->nops == 0) {
        /* should be nothing left on line */
        if (*p) {
            report_error(file, lineno, "unexpected operands for this instruction");
            return 0;
        }
        return 1;
    }

    n_toks = split_operands(p, toks, 2, file, lineno);
    if (n_toks < 0) return 0;

    if (n_toks != instr->nops) {
        if (n_toks < instr->nops)
            report_error(file, lineno, "too few operands");
        else
            report_error(file, lineno, "too many operands");
        return 0;
    }

    if (instr->nops == 2) {
        /* toks[0]=src, toks[1]=dst */
        if (!parse_operand(toks[0], &out->ops[0], file, lineno)) return 0;
        if (!parse_operand(toks[1], &out->ops[1], file, lineno)) return 0;

        /* Validate addressing modes */
        if (!(instr->src_mask & (1 << out->ops[0].mode))) {
            report_error(file, lineno, "invalid addressing mode for source operand");
            return 0;
        }
        if (!(instr->dst_mask & (1 << out->ops[1].mode))) {
            report_error(file, lineno, "invalid addressing mode for destination operand");
            return 0;
        }
    } else {
        /* 1 operand: it is the destination */
        if (!parse_operand(toks[0], &out->ops[0], file, lineno)) return 0;
        if (!(instr->dst_mask & (1 << out->ops[0].mode))) {
            report_error(file, lineno, "invalid addressing mode for operand");
            return 0;
        }
    }

    return 1;
}
