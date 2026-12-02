#ifndef COOLING_CONTROL_H
#define COOLING_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

void Cooling_UpdateReading(float fTemperature, bool bValid);
void Cooling_AdjustTarget(int32_t i32DeltaTenths);
float fCooling_GetTarget(void);
float fCooling_GetOutput(void);

#endif
