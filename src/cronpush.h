#ifndef CRONPUSH_H
#define CRONPUSH_H
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <AsyncJson.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include "wifi.h"

#endif
void pushBrewFather();
void pushFermentrack();
void pushBierBot();
void pushMQTT();
void mqttConfigChanged();
void mqttLoop();
