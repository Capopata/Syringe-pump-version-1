#include "encoder.h"
#include "pin_config.h"
#include "driver/gpio.h"

/* ===== PRIVATE STATE ===== */

static volatile long pulse_count = 0;
static volatile int direction = 0;
static volatile uint8_t last_state = 0;

static long last_count = 0;
static unsigned long last_update_time = 0;
static float speed_pps = 0;

/* ===== QUADRATURE TABLE ===== */
/*
   last_state << 2 | current_state
*/
static const int8_t encoder_table[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

/* ===== ISR ===== */
void IRAM_ATTR encoder_isr()
{
    // GPIO đọc trực tiếp (NHANH – an toàn ISR)
    uint8_t a = gpio_get_level((gpio_num_t)ENCODER_PIN_A);
    uint8_t b = gpio_get_level((gpio_num_t)ENCODER_PIN_B);

    uint8_t current_state = (a << 1) | b;
    uint8_t index = (last_state << 2) | current_state;

    int8_t delta = encoder_table[index];

    if (delta != 0) {
        pulse_count += delta;
        direction = delta;
    }

    last_state = current_state;
}
void encoder_init()
{
    pinMode(ENCODER_PIN_A, INPUT_PULLUP);
    pinMode(ENCODER_PIN_B, INPUT_PULLUP);

    last_state = (gpio_get_level((gpio_num_t)ENCODER_PIN_A) << 1)
               |  gpio_get_level((gpio_num_t)ENCODER_PIN_B);

    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A),
                    encoder_isr, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_B),
                    encoder_isr, CHANGE);

    encoder_reset();
}


void encoder_reset()
{
    noInterrupts();
    pulse_count = 0;
    direction = 0;
    interrupts();

    last_count = 0;
    speed_pps = 0;
    last_update_time = millis();
}

long encoder_get_count()
{
    noInterrupts();
    long count = pulse_count;
    interrupts();

    return count;
}

void encoder_update()
{
    unsigned long now = millis();
    unsigned long dt = now - last_update_time;

    if (dt < 50) return;

    noInterrupts();
    long count = pulse_count;
    interrupts();

    long delta = count - last_count;

    speed_pps = (delta * 1000.0f) / dt;

    last_count = count;
    last_update_time = now;
}

float encoder_get_speed()
{
    return speed_pps;
}

int encoder_get_direction()
{
    return direction;   // +1, -1 hoặc 0
}

