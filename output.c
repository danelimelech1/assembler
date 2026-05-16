#include <stdio.h>
#include <string.h>
#include "globals.h"
#include "symbol_table.h"
#include "code.h"
#include "second_pass.h"
#include "output.h"

/* Build output filename: base_name + ext */
static void make_filename(char *out, const char *base, const char *ext) {
    sprintf(out, "%s.%s", base, ext);
}

/* Write .ob file */
static void write_ob(const char *base_name, Memory *mem) {
    char fname[MAX_FILENAME + 8];
    FILE *fp;
    int   i;
    int   code_size = mem->ic - INITIAL_IC;
    int   data_size = mem->dc;

    make_filename(fname, base_name, "ob");
    fp = fopen(fname, "w");
    if (!fp) {
        fprintf(stderr, "Error: cannot create '%s'\n", fname);
        return;
    }

    /* Header: code_size data_size */
    fprintf(fp, "  %d %d\n", code_size, data_size);

    /* Code segment */
    for (i = 0; i < code_size; i++) {
        fprintf(fp, "%07d %06x\n", INITIAL_IC + i, mem->words[i]);
    }

    /* Data segment */
    for (i = 0; i < data_size; i++) {
        fprintf(fp, "%07d %06x\n", mem->ic + i, mem->data[i]);
    }

    fclose(fp);
}

/* Write .ent file */
static void write_ent(const char *base_name, SymbolTable *st) {
    char    fname[MAX_FILENAME + 8];
    FILE   *fp = NULL;
    Symbol *p  = st->head;

    /* Only create if there are entry symbols */
    while (p) {
        if (p->attributes & ATTR_ENTRY) {
            if (!fp) {
                make_filename(fname, base_name, "ent");
                fp = fopen(fname, "w");
                if (!fp) {
                    fprintf(stderr, "Error: cannot create '%s'\n", fname);
                    return;
                }
            }
            fprintf(fp, "%s %07d\n", p->name, p->value);
        }
        p = p->next;
    }
    if (fp) fclose(fp);
}

/* Write .ext file */
static void write_ext(const char *base_name, ExtRef *ext_list) {
    char   fname[MAX_FILENAME + 8];
    FILE  *fp = NULL;
    ExtRef *p = ext_list;

    while (p) {
        if (!fp) {
            make_filename(fname, base_name, "ext");
            fp = fopen(fname, "w");
            if (!fp) {
                fprintf(stderr, "Error: cannot create '%s'\n", fname);
                return;
            }
        }
        fprintf(fp, "%s %07d\n", p->name, p->addr);
        p = p->next;
    }
    if (fp) fclose(fp);
}

void write_output_files(const char *base_name, Memory *mem,
                        SymbolTable *st, ExtRef *ext_list) {
    write_ob(base_name, mem);
    write_ent(base_name, st);
    write_ext(base_name, ext_list);
}
