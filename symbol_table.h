#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "globals.h"

typedef struct Symbol {
    char name[MAX_LABEL_LEN + 1];
    int  value;
    int  attributes; /* ATTR_CODE | ATTR_DATA | ATTR_ENTRY | ATTR_EXTERN */
    struct Symbol *next;
} Symbol;

typedef struct {
    Symbol *head;
} SymbolTable;

void    st_init(SymbolTable *t);
void    st_free(SymbolTable *t);
Symbol *st_lookup(SymbolTable *t, const char *name);
int     st_insert(SymbolTable *t, const char *name, int value, int attrs);
void    st_add_attr(SymbolTable *t, const char *name, int attr);
void    st_update_data(SymbolTable *t, int icf); /* add icf to all ATTR_DATA symbols */

#endif /* SYMBOL_TABLE_H */
