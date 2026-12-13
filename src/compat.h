// ESP8266 / ESP32 compatibility layer.
// Keeps the rest of the code close to its original ESP8266 form.
#pragma once
#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>

#ifdef ESP32
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#define DEFAULT_TEMPLATE "cyd"
using fs::File; // FS_NO_GLOBALS (TFT_eSPI) can hide the global alias

// Same call, ESP32 spells it differently
#define configTzPosix(tz, s1, s2) configTzTime(tz, s1, s2)
#define hostByNameTimeout(h, ip, t) WiFi.hostByName(h, ip)

// No ESP8266-style software watchdog juggling needed on ESP32
#define wdt_enable(x) ((void)0)
#define wdt_disable() ((void)0)
#define wdt_reset() ((void)0)

// ESP8266-style directory iterator on top of the ESP32 File API
class Dir
{
    File _root, _cur;

public:
    Dir() {}
    explicit Dir(const char *path) { _root = LittleFS.open(path); }
    bool next()
    {
        if (!_root)
            return false;
        _cur = _root.openNextFile();
        return (bool)_cur;
    }
    String fileName() { return String(_cur.name()); }
    size_t fileSize() { return _cur.isDirectory() ? 0 : _cur.size(); }
    File openFile(const char *mode) { return LittleFS.open(_cur.path(), mode); }
    void rewind() { _root.rewindDirectory(); }
};
inline Dir openDir(const char *path) { return Dir(path); }

// ESP8266 seeks backwards with a positive offset from SeekEnd; ESP32 does not.
inline bool seekFromEnd(File &f, size_t back) { return f.seek(back > f.size() ? 0 : f.size() - back, fs::SeekSet); }
inline uint32_t chipId() { return (uint32_t)(ESP.getEfuseMac() >> 24); }
#else
#define DEFAULT_TEMPLATE "korev"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#define configTzPosix(tz, s1, s2) configTime(tz, s1, s2)
#define hostByNameTimeout(h, ip, t) WiFi.hostByName(h, ip, t)
inline Dir openDir(const char *path) { return LittleFS.openDir(path); }
inline bool seekFromEnd(File &f, size_t back) { return f.seek(back, SeekEnd); }
inline uint32_t chipId() { return ESP.getChipId(); }
#endif
