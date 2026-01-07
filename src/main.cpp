#include <Arduino.h>
#include "wifi_service.h"
#include "mqtt_service.h"
#include "display.h"
#include "motor_control.h"
#include "credential.h" // Để dùng biến pub_topic, client_name



PumpControl pump;  // Khởi tạo đối tượng điều khiển bơm

void setup(){
    Serial.begin(115200);

    encoder_init();
    motor_init();
    pump.begin();
};
void loop() {
    // 1. Luôn cập nhật encoder ở mỗi vòng lặp loop (nhanh nhất có thể)
    // Hàm encoder_update đã có chốt chặn dt < 10ms bên trong nên không lo quá tải.
    encoder_update();

    static unsigned long lastPrintTime = 0;
    unsigned long now = millis();

    // 2. Logic điều khiển (Ví dụ: Kiểm tra delta để dừng motor)
    long count = encoder_get_count();
    static long lastCountForLogic = 0;
    
    // Kiểm tra nhanh hơn (ví dụ mỗi 50ms) để dừng motor kịp thời
    static unsigned long lastLogicTime = 0;
    if (now - lastLogicTime >= 50) {
        long delta = count - lastCountForLogic;
        if (abs(delta) >= 5) { // Nếu đi được 5 xung thì dừng
            motor_run(0);
            delay(500); // Dừng 5 giây
        } else {
            motor_run(60); // Nếu chưa đủ thì tiếp tục chạy
        }
        lastCountForLogic = count;
        lastLogicTime = now;
    }

    // 3. Khối hiển thị (Chỉ dùng để quan sát, không ảnh hưởng logic)
    if (now - lastPrintTime >= 1000) {
        lastPrintTime = now;

        float speed = encoder_get_speed(); 
        float flowrate = pump._pulsesToMl((long)speed)*1000.0f *60.0f; // uL/s
        Serial.print("Count: ");
        Serial.print(count);
        Serial.print(" | Speed (pps): ");
        Serial.print(speed);
        Serial.print(" | Flowrate (uL/min): ");
        Serial.print(flowrate);
        Serial.print(" | Dir: ");
        Serial.println(encoder_get_direction() > 0 ? "CW" : (encoder_get_direction() < 0 ? "CCW" : "STOP"));
    }
}



/*
//--- 1. KHỞI TẠO BIẾN TOÀN CỤC (QUAN TRỌNG) ---
// Đây là nơi tạo ra biến thật sự cho các file khác "mượn" dùng
PumpControl pump;  // Khởi tạo đối tượng điều khiển bơm

// Các biến chia sẻ trạng thái (khớp với extern bên mqtt_service)
int target_volume = 0;
bool is_pumping = false;
int current_mode = 0; // 0: Auto, 1: Manual...

// Biến quản lý thời gian hiển thị
unsigned long lastDisplayTime = 0;
const long DISPLAY_INTERVAL = 500;  // Cập nhật màn hình mỗi 500ms



void setup() {
  Serial.begin(115200);

  // --- 2. KHỞI TẠO PHẦN CỨNG ---
  // Init Display trước để hiển thị trạng thái boot
  display_init(); 
  display_show_error("Booting...");

  // Khởi động logic Bơm
  pump.begin(); 
  
  // --- 3. KẾT NỐI MẠNG ---
  display_show_error("Connecting WiFi...");
  setup_wifi();

  display_show_error("Connecting MQTT...");
  setup_mqtt(); 

  Serial.println("System Ready!");
  display_show_error("READY");
  delay(1000);
}

void loop() {
  // --- 4. CÁC HÀM DUY TRÌ LIÊN TỤC (Phải chạy nhanh nhất có thể) ---
  mqtt_loop();      // Duy trì kết nối mạng
  pump.update();   
  
  // --- 5. LOGIC XỬ LÝ KHÔNG CHẶN (Non-blocking) ---
  unsigned long now = millis();

  // Cập nhật màn hình & Logic dừng bơm (500ms/lần)
  if (now - lastDisplayTime > DISPLAY_INTERVAL) {
    lastDisplayTime = now;

    state_pumping = pump.isRunning();
    
    // Lấy dữ liệu thực tế từ bơm
    float volumePumped = pump.getVolumePumped();
    float currentFlowRate = pump.getCurrentFlowRate();
    
    // --- LOGIC TỰ ĐỘNG NGẮT BƠM ---
    // Nếu đang bơm VÀ đã đặt mục tiêu VÀ đã bơm đủ lượng
    if (is_pumping && target_volume > 0 && volumePumped >= target_volume) {
       Serial.println("DONE: Da bom du luong yeu cau!");
       is_pumping = false;       // Cập nhật trạng thái
       pump.setFlowRate(0);      // Dừng motor
       
       // Gửi báo cáo hoàn thành ngay lập tức (Optional)
       mqtt_publish_status("/status", "{\"msg\":\"Finished\"}", false);
    }

    // --- HIỂN THỊ LÊN MÀN HÌNH ---
    // Tính % hoàn thành
    int percent = 0;
    if (target_volume > 0) {
      percent = (int)((volumePumped / target_volume) * 100);
      if (percent > 100) percent = 100;
    }

    // Đóng gói dữ liệu hiển thị
    SystemStatus status;
    status.connected = is_wifi_connected(); 
    status.rate = (int)currentFlowRate;
    status.target = target_volume;
    status.type = current_mode; 
    status.pumping = is_pumping;
    status.progress = percent;

    display_show_status(status);

  }
}*/