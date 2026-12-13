#ifndef _JSONCONFIG_H
#define _JSONCONFIG_H
#define ARDUINOJSON_ENABLE_ARDUINO_STRING 1
#include <string.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <AsyncJson.h>
#include <LittleFS.h>
#include "config.h"

struct iSpindHub
{
    // Stores iSpindHub configuration
    char name[32];
    char TZ[64];
    int dst_offset;
    char screen_template[32];
    void load(JsonObjectConst);
    void save(JsonObject) const;
};

struct ApConfig
{
    // Stores Access Point configuration
    char ssid[32];
    char passphrase[64];

    void load(JsonObjectConst);
    void save(JsonObject) const;
};

struct URLTarget
{
    // Stores URL Target configuration
    char url[128];
    int freq;
    bool update;

    void load(JsonObjectConst);
    void save(JsonObject) const;
};

struct KeyTarget
{
    // Stores Key Target configurations
    char key[64];
    int channel;
    int freq;
    bool update;

    void load(JsonObjectConst);
    void save(JsonObject) const;
};

struct MqttConfig
{
    // Stores MQTT broker configuration (empty host = disabled)
    char host[64];
    int port;
    char user[32];
    char pass[64];
    char topic[48]; // base topic, e.g. "ispindhub"
    bool hadiscovery;
    int freq; // minutes
    bool update;

    void load(JsonObjectConst);
    void save(JsonObject) const;
};

struct Config
{
    // Stores the complete configuration
    char hostname[32];
    iSpindHub ispindhub;
    ApConfig apconfig;
    URLTarget urltarget;
    URLTarget bpiless;
    URLTarget fermentrack;
    KeyTarget brewersfriend;
    KeyTarget brewfather;
    KeyTarget bierbot;
    MqttConfig mqtt;
    bool nodrd;

    void load(JsonObjectConst);
    void save(JsonObject) const;
};

bool deleteConfigFile();
bool loadConfig();
bool saveConfig();
bool loadFile();
bool saveFile();
bool printConfig();
bool printFile();
bool serializeConfig(Print &);
bool deserializeConfig(Stream &);
bool merge(JsonVariant, JsonVariantConst);
bool mergeJsonObject(JsonVariantConst);
bool mergeJsonString(String);

#endif // _JSONCONFIG_H