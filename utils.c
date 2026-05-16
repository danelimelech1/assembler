#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "utils.h"

int g_has_errors = 0;

char *skip_spaces(char *s) {
    while (*s && isspace((unsigned char)*s))
        s++;
    return s;
}

void trim_end(char *s) {
    int len = (int)strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        len--;
    s[len] = '\0';
}

int is_empty_or_comment(const char *s) {
    while (*s && isspace((unsigned char)*s))
        s++;
    return (*s == '\0' || *s == ';');
}

/* Returns 0-7 if s is "r0"-"r7", otherwise -1 */
int parse_register(const char *s) {
    if (s[0] == 'r' && s[1] >= '0' && s[1] <= '7' && s[2] == '\0')
        return s[1] - '0';
    return -1;
}

/* Parses decimal integer from s (with optional +/-), sets *val. Returns 1 on success. */
int parse_integer(const char *s, int *val) {
    char *end;
    long v;
    if (!s || !*s)
        return 0;
    v = strtol(s, &end, 10);
    if (*end != '\0')
        return 0;
    *val = (int)v;
    return 1;
}

static const char *reserved_words[] = {
    "mov","cmp","add","sub","lea","clr","not","inc","dec",
    "jmp","bne","jsr","red","prn","rts","stop",
    "r0","r1","r2","r3","r4","r5","r6","r7",
    ".data",".string",".entry",".extern",
    NULL
};

int is_reserved(const char *s) {
    int i;
    for (i = 0; reserved_words[i]; i++)
        if (strcmp(s, reserved_words[i]) == 0)
            return 1;
    return 0;
}

/* Valid label: starts with alpha, followed by alnum, max 31 chars, not reserved */
int is_valid_label(const char *s) {
    int i;
    if (!s || !*s)
        return 0;
    if (!isalpha((unsigned char)s[0]))
        return 0;
    for (i = 1; s[i]; i++) {
        if (!isalnum((unsigned char)s[i]))
            return 0;
    }
    if (i > MAX_LABEL_LEN)
        return 0;
    if (is_reserved(s))
        return 0;
    return 1;
}

void report_error(const char *filename, int lineno, const char *msg) {
    fprintf(stderr, "Error: %s:%d: %s\n", filename, lineno, msg);
    g_has_errors = 1;
}

void report_errorf(const char *filename, int lineno, const char *fmt, const char *arg) {
    char buf[512];
    sprintf(buf, fmt, arg);
    report_error(filename, lineno, buf);
}
