#ifndef PROCESSING_H
#define PROCESSING_H

#include <stdint.h>

void Processing_Init(void);

float Processing_GetFrequency(const uint16_t *samples);

float Processing_GetSpeed(float frequency,
                          float carrier_frequency);

#endif
