#ifndef UTILS_H
#define UTILS_H

char *skip_spaces(char *s);
void  trim_end(char *s);
int   is_empty_or_comment(const char *s);
int   parse_register(const char *s);
int   parse_integer(const char *s, int *val);
int   is_valid_label(const char *s);
int   is_reserved(const char *s);
void  report_error(const char *filename, int lineno, const char *msg);
void  report_errorf(const char *filename, int lineno, const char *fmt, const char *arg);

#endif /* UTILS_H */
