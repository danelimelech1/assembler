#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "globals.h"
#include "utils.h"
#include "symbol_table.h"
#include "code.h"
#include "first_pass.h"
#include "second_pass.h"
#include "output.h"

/*
 * Build the .as filename and the base name from the argument.
 * The argument is given WITHOUT the .as extension.
 */
static void make_source_filename(const char *arg, char *src_buf, char *base_buf) {
    sprintf(src_buf,  "%s.as", arg);
    sprintf(base_buf, "%s",    arg);
}

static int assemble_file(const char *arg) {
    char       src[MAX_FILENAME + 8];
    char       base[MAX_FILENAME + 8];
    SymbolTable st;
    Memory      mem;
    ExtRef     *ext_list = NULL;
    int         saved_errors;
    int         ok;

    make_source_filename(arg, src, base);

    st_init(&st);
    mem_init(&mem);

    /* Save error count before this file */
    saved_errors = g_has_errors;
    g_has_errors = 0;

    printf("Assembling: %s\n", src);

    /* First pass */
    ok = first_pass(src, &st, &mem);

    if (g_has_errors) {
        fprintf(stderr, "Errors in first pass of '%s'; skipping second pass.\n", src);
        st_free(&st);
        g_has_errors = saved_errors ? 1 : g_has_errors;
        return FAILURE;
    }

    /* Second pass */
    ok = second_pass(src, &st, &mem, &ext_list);

    if (!g_has_errors) {
        write_output_files(base, &mem, &st, ext_list);
        printf("Output written: %s.ob", base);
        if (ext_list)  printf(", %s.ext", base);
        {
            Symbol *p = st.head;
            while (p) {
                if (p->attributes & ATTR_ENTRY) { printf(", %s.ent", base); break; }
                p = p->next;
            }
        }
        printf("\n");
    } else {
        fprintf(stderr, "Errors found in '%s'; no output files created.\n", src);
    }

    free_ext_list(ext_list);
    st_free(&st);

    /* Restore global error flag */
    if (saved_errors) g_has_errors = 1;

    (void)ok;
    return g_has_errors ? FAILURE : SUCCESS;
}

int main(int argc, char *argv[]) {
    int i;
    int any_error = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: assembler <file1> [<file2> ...]\n");
        fprintf(stderr, "  (provide file names WITHOUT the .as extension)\n");
        return 1;
    }

    for (i = 1; i < argc; i++) {
        g_has_errors = 0;
        if (assemble_file(argv[i]) != SUCCESS)
            any_error = 1;
    }

    return any_error ? 1 : 0;
}
