#include "motor.h"
#include "pin_config.h"

void motor_init() {
    // 1. Cấu hình chân GPIO
    pinMode(PIN_IN1, OUTPUT);
    pinMode(PIN_IN2, OUTPUT);
    pinMode(PIN_SLEEP, OUTPUT);

    // 2. Gắn PWM vào chân IN1 và IN2
    // Thay vì digitalWrite High/Low, ta dùng PWM để chỉnh tốc độ
    ledcSetup(CH_IN1, PWM_FREQ, PWM_RES);
    ledcSetup(CH_IN2, PWM_FREQ, PWM_RES);
    
    ledcAttachPin(PIN_IN1, CH_IN1);
    ledcAttachPin(PIN_IN2, CH_IN2);

    // 3. Trạng thái ban đầu: Dừng và Enable Driver
    digitalWrite(PIN_SLEEP, HIGH); // Luôn bật chip Driver như code mẫu
    motor_stop();
}

// Hàm chạy motor (Gộp cả chiều và tốc độ)
// speed: Giá trị từ -100 (lùi max) đến 100 (tiến max). 0 là dừng.
void motor_run(int speed_percent) {
    // Giới hạn đầu vào
    if (speed_percent > 100) speed_percent = 100;
    if (speed_percent < -100) speed_percent = -100;

    // Đổi % sang giá trị PWM (0-PWM_MAX)
    int pwm_value = map(abs(speed_percent), 0, 100, 0, PWM_MAX);

    if (speed_percent > 0) {
        // --- QUAY THUẬN (Theo code mẫu: IN1=LOW, IN2=HIGH) ---
        // IN1 = 0 (LOW)
        // IN2 = pwm_value (Thay cho HIGH để chỉnh tốc độ)
        ledcWrite(CH_IN1, pwm_value);
        ledcWrite(CH_IN2, 0); 
    } 
    else if (speed_percent < 0) {
        // --- QUAY NGƯỢC (Theo code mẫu: IN1=HIGH, IN2=LOW) ---
        // IN1 = pwm_value (Thay cho HIGH)
        // IN2 = 0 (LOW)
        ledcWrite(CH_IN1, 0);
        ledcWrite(CH_IN2, pwm_value);
    } 
    else {
        // --- DỪNG ---
        motor_stop();
    }
}

void motor_stop() {
    // IN1 = LOW, IN2 = LOW
    ledcWrite(CH_IN1, 0);
    ledcWrite(CH_IN2, 0);
}

// motor.cpp (DRV8833 short brake)
void motor_brake() {
    // IN1 = HIGH, IN2 = HIGH
    ledcWrite(CH_IN1, PWM_MAX);
    ledcWrite(CH_IN2, PWM_MAX);
}
