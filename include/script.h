#ifndef SCRIPT_H
#define SCRIPT_H

#include <stdint.h>

void script_set_var(const char* name, int32_t value);
int script_get_var(const char* name, int32_t* out_val);
void script_list_vars(void);
void script_expand_vars(const char* src, char* dst, int max_len);
int32_t script_eval_expr(const char* expr, int* ok);
void script_run(const char* code);

#endif
