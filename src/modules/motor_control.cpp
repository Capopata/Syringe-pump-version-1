#include "motor_control.h"

PumpControl::PumpControl() {}

void PumpControl::begin() {
    // Đảm bảo driver phần cứng đã được init
     motor_init();   // Uncomment nếu main.cpp chưa gọi
     encoder_init(); // Uncomment nếu main.cpp chưa gọi
}

// Chuyển đổi từ ML sang số Xung
// (Hàm này giữ nguyên vì nó tính dựa trên kích thước vật lý mm)
float PumpControl::_mlToPulses(float ml) {
    if (ml == 0) return 0;
    
    // Diện tích mặt cắt xi lanh (mm^2) = PI * r^2
    float area = PI * pow((SYRINGE_DIAMETER_MM / 2.0f), 2);
    
    // Chiều dài cần đẩy (mm) = Thể tích (mm^3) / Diện tích
    float distance_mm = (ml * 1000.0f) / area;
    
    // Số vòng quay trục vitme
    float revs_output = distance_mm / LEAD_SCREW_PITCH_MM;
    
    // Số vòng quay motor (qua hộp số)
    float revs_motor = revs_output * GEAR_RATIO;
    
    // Tổng số xung
    return revs_motor * MOTOR_CPR;
}

// Chuyển từ xung sang ml (để hiển thị thể tích đã bơm)
float PumpControl::_pulsesToMl(long pulses) {
    float area = PI * pow((SYRINGE_DIAMETER_MM / 2.0f), 2);
    float revs_motor = (float)pulses / MOTOR_CPR;
    float revs_output = revs_motor / GEAR_RATIO;
    float distance_mm = revs_output * LEAD_SCREW_PITCH_MM;
    return (distance_mm * area) / 1000.0f;
}

// --- PHẦN ĐÃ SỬA ĐỔI: Nhận uL/s ---
void PumpControl::setFlowRate(float uL_s) {
    // Lưu lại giá trị cài đặt (để debug hoặc hiển thị)
    _targetFlow_uL_s = uL_s; 

    if (uL_s <= 0) {
        _mode = MODE_STOP;
        motor_stop();
        return;
    }

    // 1. Quy đổi uL/s sang ml/s
    // 1 ml = 1000 uL => 1 uL = 0.001 ml
    float ml_s = uL_s / 1000.0f;

    // 2. Tính tốc độ mục tiêu (PPS - Pulse Per Second)
    // Hàm _mlToPulses nhận đầu vào là ml (thể tích), 
    // nên truyền ml/s vào sẽ ra pulses/s
    _targetPPS = _mlToPulses(ml_s);

    Serial.print("Target Flow: "); Serial.print(uL_s);
    Serial.print(" uL/s | Target PPS: "); Serial.println(_targetPPS);

    // Quyết định chế độ dựa trên tốc độ PPS
    if (_targetPPS < PPS_THRESHOLD) {
        _mode = MODE_BURST;
        _burstState = BURST_IDLE;
        
        // Tính chu kỳ Burst (ms)
        if (_targetPPS > 0) {
            _burstCycleMs = (unsigned long)((BURST_PULSE_STEP / _targetPPS) * 1000.0f);
        }
        Serial.print("Mode: BURST | Cycle: "); Serial.print(_burstCycleMs); Serial.println(" ms");

    } else {
        _mode = MODE_PID;
        _integral = 0; // Reset PID
        _lastError = 0;
        Serial.println("Mode: PID");
    }
}

void PumpControl::update() {
    // 1. Cập nhật encoder (tính toán vận tốc thực)
    encoder_update();

    // 2. Chạy logic điều khiển
    switch (_mode) {
        case MODE_PID:
            _runPID();
            break;
        case MODE_BURST:
            _runBurst();
            break;
        case MODE_STOP:
        default:
            motor_stop();
            break;
    }
}

void PumpControl::_runPID() {
    unsigned long now = millis();
    if (now - _lastPIDTime < 50) return; // PID chạy mỗi 50ms

    float currentPPS = encoder_get_speed(); // Lấy tốc độ thực từ driver
    float error = _targetPPS - currentPPS;

    // Tính toán P-I
    _integral += (error * 0.05f); // dt = 0.05s
    
    // Giới hạn Integral (Anti-windup)
    if (_integral > 100) _integral = 100;
    if (_integral < -100) _integral = -100;

    float output = (_kp * error) + (_ki * _integral);

    // Chuyển output thành % PWM
    int pwm_out = (int)output;
    
    if (pwm_out > 100) pwm_out = 100;
    if (pwm_out < 0) pwm_out = 0;

    motor_run(pwm_out);

    _lastError = error;
    _lastPIDTime = now;
}

void PumpControl::_runBurst() {
    unsigned long now = millis();
    long currentPulse = encoder_get_count();

    switch (_burstState) {
        case BURST_IDLE:
//            Serial.println("Burst IDLE...");
            _burstStartPulse = currentPulse;
            _burstTargetPulses = _burstStartPulse + BURST_PULSE_STEP;
            _burstRunStartTime = now;
            
            motor_stop();
            motor_run(BURST_SPEED_PWM);
            _burstState = BURST_PUMPING;
            
            break;

        case BURST_PUMPING:
//            Serial.println("Burst PUMPING...");
            if (currentPulse >= _burstTargetPulses) {
                Serial.println("Burst COMPLETE!");
                motor_brake(); // Dừng gấp cho chính xác
                unsigned long runTime = now - _burstRunStartTime;
                _burstStopTime = now;
                if (_burstCycleMs > runTime)
                    _burstNextStartTime = now + (_burstCycleMs - runTime);
                else
                    _burstNextStartTime = now;

                _burstState = BURST_WAITING;
                break;
            }
            // Timeout an toàn
            if (now - _burstRunStartTime > 2000) {
//                Serial.println("Burst TIMEOUT!");
                motor_stop();
                _burstState = BURST_WAITING;
                _burstNextStartTime = now + 200; // nghỉ rồi thử lại
            }
            break;

        case BURST_WAITING:
            motor_stop();   // <<< BẮT BUỘC
//            Serial.println("Burst WAITING...");
            if (now >= _burstNextStartTime) {
                _burstState = BURST_IDLE;
            }
            break;
        default:
            _burstState = BURST_IDLE;
            break;
    }
}

// Trả về thể tích đã bơm (Đơn vị ML)
// Nếu bạn muốn hiển thị uL thì nhân 1000 ở bên ngoài hoặc sửa hàm này
float PumpControl::getVolumePumped() {
    return _pulsesToMl(encoder_get_count());
}

void PumpControl::resetVolume() {
    encoder_reset();
}