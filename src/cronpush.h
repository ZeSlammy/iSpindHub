#ifndef CRONPUSH_H
#define CRONPUSH_H
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <AsyncJson.h>
#include "compat.h"
#include "compat.h"
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include "wifimgr.h"

#endif
void pushBrewFather();
void pushFermentrack();
void pushBierBot();
void pushMQTT();
void mqttConfigChanged();
void mqttLoop();
