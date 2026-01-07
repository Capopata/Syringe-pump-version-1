#include "mqtt_service.h"

WiFiClientSecure espClient;
PubSubClient client(espClient);
unsigned long last_publish_time = 0;

bool state_pumping = false;   // Trạng thái thực tế

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    
    // Last Will
    String willTopic = pub_topic + "/current_para";
    // Giá trị mặc định khi mất kết nối
    char willPayload[] = "{\"connected\": 0}"; 

    if (client.connect("ESP32_Syringe", mqtt_user, mqtt_pass, willTopic.c_str(), 1, true, willPayload)) {
      Serial.println("connected");
      String subPath = sub_topic + client_name;
      client.subscribe(subPath.c_str());
      
      // Gửi thông báo đã kết nối
      client.publish(willTopic.c_str(), "{\"connected\": 1}", true);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      delay(5000);
    }
  }
}

void onCommandUpdate(char* topic, byte* message, unsigned int length) {
  String messageTemp;
  for (int i = 0; i < length; i++) {
    messageTemp += (char)message[i];
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, messageTemp);
  
  if (!error) {
    // 1. Lấy dữ liệu từ JSON (chấp nhận cả viết hoa/viết thường)
    double rate = 0;
    if (doc.containsKey("rate")) rate = doc["rate"].as<double>();
    else if (doc.containsKey("Rate")) rate = doc["Rate"].as<double>();

    double target = 0;
    if (doc.containsKey("target")) target = doc["target"].as<double>();
    else if (doc.containsKey("Target")) target = doc["Target"].as<double>();

    int type = 0; // Có thể dùng để set Mode nếu cần
    if (doc.containsKey("type")) type = doc["type"].as<int>();
    else if (doc.containsKey("Type")) type = doc["Type"].as<int>();

    int pumping = 0; // 0: Stop, 1: Start
    if (doc.containsKey("pumping")) pumping = doc["pumping"].as<int>();
    else if (doc.containsKey("Pumping")) pumping = doc["Pumping"].as<int>();

    // 2. Cập nhật logic điều khiển Bơm
    target_volume = target;
    is_pumping = (pumping == 1);


    if (is_pumping) {
        pump.setFlowRate(rate);
    } else {
        pump.setFlowRate(0);
    }


    // 3. Phản hồi lại app ngay lập tức để xác nhận
    String response = "{\"connected\": 1," + messageTemp + "}"; 
    // Lưu ý: JSON response ở đây cần format đúng chuẩn nếu Flutter yêu cầu strict JSON
    client.publish((pub_topic + "/current_para").c_str(), ("{\"connected\": 1, " + messageTemp.substring(1)).c_str(), true);
  }
}

void setup_mqtt() {
  espClient.setInsecure();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(onCommandUpdate);
}

void mqtt_loop() {
  // 1. Kiểm tra kết nối
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // 2. Gửi dữ liệu định kỳ (Mỗi 1000ms = 1 giây)
  unsigned long now = millis();
  if (now - last_publish_time > 1000) {
    last_publish_time = now;

    // --- LẤY DỮ LIỆU THỰC TẾ ---
    double current_rate = 0; 
    double current_progress = 0;
    
    // current_rate = pump.getFlowRate(); 
    // current_progress = pump.getInfusedVolume(); 

    // --- TẠO JSON ĐỂ GỬI ---
    JsonDocument doc;
    
    doc["MQTT"] = 1;                // 1. Trạng thái kết nối
    doc["Rate"] = current_rate;     // 2. Tốc độ hiện tại
    doc["Target"] = target_volume;  // 3. Mục tiêu
    doc["Mode"] = current_mode;     // 4. Chế độ (VD: Mode int)
    doc["Pumping"] = pump.isRunning() ? 1 : 0;
    doc["progress"] = current_progress;  // 6. Tiến độ (đã bơm được bao nhiêu)

    // Chuyển JSON thành chuỗi String
    String output;
    serializeJson(doc, output);

    // --- GỬI LÊN MQTT ---
    // Topic: status/client1/current_para
    String topic = String(pub_topic) + String(client_name) + "/current_para";
    client.publish(topic.c_str(), output.c_str());

    Serial.print("Da gui JSON: ");
    Serial.println(output);
  }
}

void mqtt_publish_status(const char* topic_suffix, const char* payload, bool retained) {
  String fullTopic = pub_topic + topic_suffix;
  client.publish(fullTopic.c_str(), payload, retained);
}