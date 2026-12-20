#ifndef EDITOR_H
#define EDITOR_H

void editor_open(const char* filename);
int editor_is_active(void);
void editor_handle_key(char c);

#endif
