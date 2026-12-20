#ifndef SPEAKER_H
#define SPEAKER_H

#include <stdint.h>

void speaker_play(uint32_t freq);
void speaker_stop(void);
void beep(uint32_t freq, uint32_t duration_ms);

#endif
