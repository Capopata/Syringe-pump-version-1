#pragma once
#include <Arduino.h>

/* ===== API ===== */

void encoder_init();
void encoder_reset();

// Position
long encoder_get_count();

// Speed
void encoder_update();          // gọi định kỳ
float encoder_get_speed();      // pulses / second

// Direction
int encoder_get_direction();    // +1 / -1 / 0
