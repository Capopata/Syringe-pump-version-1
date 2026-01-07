#include "wifi_service.h"
#include <WiFi.h>
#include "credential.h"

const char* ssid ="UET-Wifi-Office-Free 2.4Ghz"; //"Tang 3";
const char*  password = "";//"6666tam8888";

// ===== HiveMQ Cloud Info =====
const char* mqtt_server = "ea8c30b2c5a541c3a77dae7306f093e1.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_user = "bruhwhy";
const char* mqtt_pass = "Hello123456";

//mqtt pub sub topic
String  pub_topic = "status/";
String   sub_topic = "command/";
String   client_name = "client1";


void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

bool is_wifi_connected() {
  return WiFi.status() == WL_CONNECTED;
}