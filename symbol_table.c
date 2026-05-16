#include <stdlib.h>
#include <string.h>
#include "globals.h"
#include "symbol_table.h"

void st_init(SymbolTable *t) {
    t->head = NULL;
}

void st_free(SymbolTable *t) {
    Symbol *p = t->head, *next;
    while (p) {
        next = p->next;
        free(p);
        p = next;
    }
    t->head = NULL;
}

Symbol *st_lookup(SymbolTable *t, const char *name) {
    Symbol *p = t->head;
    while (p) {
        if (strcmp(p->name, name) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

int st_insert(SymbolTable *t, const char *name, int value, int attrs) {
    Symbol *s;
    if (st_lookup(t, name))
        return FAILURE;
    s = (Symbol *)malloc(sizeof(Symbol));
    if (!s)
        return FAILURE;
    strncpy(s->name, name, MAX_LABEL_LEN);
    s->name[MAX_LABEL_LEN] = '\0';
    s->value = value;
    s->attributes = attrs;
    s->next = t->head;
    t->head = s;
    return SUCCESS;
}

void st_add_attr(SymbolTable *t, const char *name, int attr) {
    Symbol *s = st_lookup(t, name);
    if (s)
        s->attributes |= attr;
}

void st_update_data(SymbolTable *t, int icf) {
    Symbol *p = t->head;
    while (p) {
        if (p->attributes & ATTR_DATA)
            p->value += icf;
        p = p->next;
    }
}
