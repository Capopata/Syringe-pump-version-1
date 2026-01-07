#pragma once


#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "mqtt_service.h"
#include "credential.h"
#include "motor_control.h" // Thêm thư viện này

// KHAI BÁO EXTERN: Để truy cập đối tượng 'pump' và biến trạng thái từ main.cpp
extern PumpControl pump; 
extern int target_volume; // Biến lưu thể tích mục tiêu
extern bool is_pumping;   // Biến trạng thái pumping
extern int current_mode;      // Biến Mode (Ví dụ: 0=Auto, 1=Manual...)

// Biến lưu thời gian để gửi định kỳ
extern unsigned long last_publish_time;
extern WiFiClientSecure espClient;
extern PubSubClient client;
extern bool state_pumping;
// Forward declaration
void onCommandUpdate(char* topic, byte* message, unsigned int length);
void setup_mqtt();
void mqtt_loop();
void mqtt_publish_status(const char* topic_suffix, const char* payload, bool retained);
void reconnect();
