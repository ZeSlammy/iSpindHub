#ifndef WEB_H
#define WEB_H
#include <ArduinoLog.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <AsyncJson.h>
#include "compat.h"
#ifdef ESP32
#include <AsyncTCP.h>
#else
#include <ESPAsyncTCP.h>
#endif
#define WEBSERVER_H
#include <ESPAsyncWebServer.h>
// #include <AsyncWebServer.h>
#include "screen.h"
#include <WiFiUdp.h>
#include "ntp.h"
#include <time.h>
#include <StreamUtils.h>
#include "wifimgr.h"
#include "uptime.h"
#ifndef USE_LITTLEFS
#define USE_LITTLEFS
#endif
void initWebServer();
void setRegPageAliases();
void setActionPageHandlers();
void setJsonHandlers();
void setSettingsAliases();

bool handleiSpindHubPost(AsyncWebServerRequest *request);
bool handleURLTargetPost(AsyncWebServerRequest *request);
bool handleBrewfatherTargetPost(AsyncWebServerRequest *request);
bool handleBPiLessPost(AsyncWebServerRequest *request);
bool handleApConfigPost(AsyncWebServerRequest *request);
bool handleFermentrackPost(AsyncWebServerRequest *request);
bool handleBierBotPost(AsyncWebServerRequest *request);
bool handleMqttPost(AsyncWebServerRequest *request);
void mqttConfigChanged();
bool handleTemplatePost(AsyncWebServerRequest *request);
void handleTemplateUpload(AsyncWebServerRequest *request, const String& filename, size_t index, uint8_t *data, size_t len, bool final);

#define LOG_LEVEL LOG_LEVEL_VERBOSE
extern struct Config config;
extern const size_t capacityDeserial;
extern const size_t capacitySerial;
extern const char *resetReason[];
extern const char *resetDescription[];

bool saveConfig();
bool saveFile();
bool serializeConfig(Print &);
bool deserializeConfig(Stream &);
#define stringify(s) _stringifyDo(s)
#define _stringifyDo(s) #s

const char *build();
const char *branch();
const char *version();

#endif //