#pragma once
#include <Arduino.h>
#include "motor.h"   // Tự tìm thấy nhờ build_flags
#include "encoder.h" // Tự tìm thấy nhờ build_flags

// Các chế độ hoạt động
enum ControlMode {
    MODE_STOP,
    MODE_PID,
    MODE_BURST
};
// Trạng thái của Burst Mode
enum BurstState {
    BURST_IDLE,
    BURST_PUMPING,
    BURST_WAITING
};

class PumpControl {
public:
    PumpControl();

    // Cấu hình thông số cơ khí (gọi 1 lần trong setup)
    void begin();

    // Cài đặt lưu lượng (uL/min)
    void setFlowRate(float uL_min);

    // Hàm cập nhật (gọi liên tục trong loop)
    void update();

    // Lấy tổng thể tích đã bơm (uL)
    float getVolumePumped();
    
    // Reset thể tích về 0
    void resetVolume();

    float _pulsesToMl(long pulses);

    float getCurrentFlowRate() { return _targetFlow_uL_s; } // Lấy tốc độ đang cài đặt
    ControlMode getMode() { return _mode; } // Lấy chế độ đang chạy
    bool isRunning() { return _mode != MODE_STOP; }

    float getVolumePumped_uL() { return getVolumePumped() * 1000.0f; }
private:
    // --- Cấu hình xi lanh & Motor (Sửa trực tiếp tại đây hoặc tạo hàm set) ---
    const float SYRINGE_DIAMETER_MM = 6.0f; // Ví dụ: Bơm tiêm 20ml ~ 20mm
    const float LEAD_SCREW_PITCH_MM = 2.0f;  // Bước ren vitme (mm/vòng)
    const float GEAR_RATIO          = 100.0f;  // Tỉ số truyền (nếu nối trục trực tiếp thì là 1)
    const float MOTOR_CPR           = 28.0f; // Số xung/vòng của Encoder (CPR = PPR * 4)

    // Ngưỡng chuyển đổi chế độ (Pulse Per Second)
    // Nếu tốc độ yêu cầu < 50 xung/giây -> Chuyển sang Burst Mode
    const float PPS_THRESHOLD = 28.0f; 

    // --- Biến trạng thái ---
    ControlMode _mode = MODE_STOP;
    float _targetFlow_uL_s = 0;
    float _targetPPS = 0; // Target Pulses Per Second

    // --- PID Variables ---
    float _kp = 0.5f, _ki = 0.2f, _kd = 0.0f;
    float _integral = 0;
    float _lastError = 0;
    unsigned long _lastPIDTime = 0;

    // --- Burst Mode Variables ---
    BurstState _burstState = BURST_IDLE;
    long _burstStartPulse = 0;
    long _burstTargetPulses = 0;
    unsigned long _burstStopTime = 0;
    unsigned long _burstRunStartTime;   // mốc bắt đầu chạy
    unsigned long _burstNextStartTime;  // mốc bắt đầu burst tiếp theo

    unsigned long _burstCycleMs = 0;
    const int BURST_PULSE_STEP = 5; // Mỗi lần nhích 10 xung
    const int BURST_SPEED_PWM = 60;  // Tốc độ khi nhích (0-100%)

    // --- Helper Functions ---
    void _runPID();
    void _runBurst();
    float _mlToPulses(float ml);
};