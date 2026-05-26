#ifndef CONFIG_H
#define CONFIG_H

String ssidAP     = "ESP_LAMP";
String passwordAP = "ESP8266123";

char ssidCLI[33]     = "";
char passwordCLI[65] = "";

const char* mqtt_broker = "broker.emqx.io";
const int   mqtt_port   = 1883;
String mqtt_topic_base  = "esp_lamp";

const int led      = 2;
const int lamp_led = 2;

#define EEPROM_SIZE       128
#define EEPROM_FLAG_ADDR  0
#define EEPROM_SSID_ADDR  1
#define EEPROM_PASS_ADDR  34
#define EEPROM_VALID_FLAG 0xA5

#endif
