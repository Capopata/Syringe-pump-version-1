#pragma once
#include <Arduino.h>

/* ===== STRUCT ===== */

struct SystemStatus {
    bool connected;
    float  rate;
    float  target;
    int  type;
    bool pumping;
    int  progress;
};

/* ===== API ===== */

void display_init();
void display_show_status(const SystemStatus& status);
void display_show_error(const char* msg);
