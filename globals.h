#ifndef GLOBALS_H
#define GLOBALS_H

#define MAX_LINE_LEN    82
#define MAX_LABEL_LEN   31
#define MAX_FILENAME    256
#define INITIAL_IC      100
#define MAX_MEMORY      4096

/* Addressing modes */
#define MODE_IMMEDIATE  0
#define MODE_DIRECT     1
#define MODE_RELATIVE   2
#define MODE_REGISTER   3
#define MODE_NONE      -1

/* Mode bitmasks */
#define MASK_IMMEDIATE  1
#define MASK_DIRECT     2
#define MASK_RELATIVE   4
#define MASK_REGISTER   8

/* ARE field values (bits 2, 1, 0) */
#define ARE_A  4
#define ARE_R  2
#define ARE_E  1

/* Symbol attributes */
#define ATTR_CODE    1
#define ATTR_DATA    2
#define ATTR_ENTRY   4
#define ATTR_EXTERN  8

/* Directive types */
#define DIR_DATA    1
#define DIR_STRING  2
#define DIR_ENTRY   3
#define DIR_EXTERN  4

#define SUCCESS 0
#define FAILURE 1

extern int g_has_errors;

#endif /* GLOBALS_H */
