#ifndef CRED_H
#define CRED_H
#include <Arduino.h>
// wifi
/*String ssid = "P1009";
String password = "0983652208";
*/
extern const char* ssid ;
extern const char*  password ;

// ===== HiveMQ Cloud Info =====
extern const char* mqtt_server ;
extern const int mqtt_port ;
extern const char* mqtt_user;
extern const char* mqtt_pass ;

//mqtt pub sub topic
extern String   pub_topic;
extern String  sub_topic ;
extern String   client_name ;

#endif