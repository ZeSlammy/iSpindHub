#include "cronpush.h"
#include <PubSubClient.h>
#include <ArduinoLog.h>
#include "jsonconfig.h"

// MQTT publisher: sends the last reading of every iSpindel to a broker.
//   <topic>/<name>/state   JSON payload (retained)
//   <topic>/status         online/offline (LWT)
// Optionally announces Home Assistant MQTT-discovery entities.

extern Config config;

static WiFiClient mqttNet;
static PubSubClient mqttClient(mqttNet);
static bool configChanged = false;
static String announced; // "|name|" list of devices already announced to HA

static String safeName(const String &in)
{
    String out = in;
    for (unsigned i = 0; i < out.length(); i++)
    {
        char c = out[i];
        if (!isalnum(c) && c != '_' && c != '-')
            out.setCharAt(i, '_');
    }
    return out;
}

void mqttConfigChanged()
{
    // Called after settings are saved; applied on the next push (never from the web callback)
    configChanged = true;
}

static bool mqttConnect()
{
    if (mqttClient.connected())
        return true;
    mqttNet.setTimeout(5000);
    mqttClient.setServer(config.mqtt.host, config.mqtt.port);
    mqttClient.setBufferSize(768);
    // Stay connected between pushes; the broker publishes the LWT ('offline') only if we vanish
    mqttClient.setKeepAlive(90); // pinged from mqttLoop() in the main loop
    String clientId = String("ispindhub-") + String(ESP.getChipId(), HEX);
    String status = String(config.mqtt.topic) + "/status";
    bool ok;
    if (strlen(config.mqtt.user) > 0)
        ok = mqttClient.connect(clientId.c_str(), config.mqtt.user, config.mqtt.pass, status.c_str(), 0, true, "offline");
    else
        ok = mqttClient.connect(clientId.c_str(), NULL, NULL, status.c_str(), 0, true, "offline");
    if (!ok)
    {
        Log.error(F("MQTT connect to %s:%d failed, state=%d." CR), config.mqtt.host, config.mqtt.port, mqttClient.state());
        return false;
    }
    mqttClient.publish(status.c_str(), "online", true);
    return true;
}

static void announce(const String &name, const String &stateTopic, const char *tempUnit)
{
    struct Sensor
    {
        const char *key, *label, *unit, *devClass, *category;
    };
    const Sensor sensors[] = {
        {"gravity", "Gravity", "SG", NULL, NULL},
        {"temperature", "Temperature", tempUnit, "temperature", NULL},
        {"angle", "Angle", "°", NULL, NULL},
        {"battery", "Battery", "V", "voltage", "diagnostic"},
        {"rssi", "Signal", "dBm", "signal_strength", "diagnostic"},
    };
    String id = safeName(name);
    for (const Sensor &s : sensors)
    {
        JsonDocument d;
        d["name"] = s.label;
        d["uniq_id"] = String("ispindhub_") + id + "_" + s.key;
        d["stat_t"] = stateTopic;
        d["val_tpl"] = String("{{ value_json.") + s.key + " }}";
        d["unit_of_meas"] = s.unit;
        d["avty_t"] = String(config.mqtt.topic) + "/status";
        d["stat_cla"] = "measurement";
        if (s.devClass)
            d["dev_cla"] = s.devClass;
        if (s.category)
            d["ent_cat"] = s.category;
        JsonObject dev = d["dev"].to<JsonObject>();
        dev["ids"][0] = String("ispindhub_") + id;
        dev["name"] = name;
        dev["mdl"] = "iSpindel";
        dev["mf"] = "iSpindHub";
        String payload;
        serializeJson(d, payload);
        String topic = String("homeassistant/sensor/ispindhub_") + id + "/" + s.key + "/config";
        mqttClient.publish(topic.c_str(), payload.c_str(), true);
    }
}

void mqttLoop()
{
    // Keep-alive pings; call often from the main loop
    if (mqttClient.connected())
        mqttClient.loop();
}

void pushMQTT()
{
    if (configChanged)
    {
        configChanged = false;
        mqttClient.disconnect();
        announced = "";
    }
    if (strlen(config.mqtt.host) == 0)
        return;
    if (!mqttConnect())
        return;

    Log.notice(F("MQTT: connected, publishing readings." CR));
    Dir dir = LittleFS.openDir("/data");
    while (dir.next())
    {
        String fname = dir.fileName();
        if (!fname.endsWith(".csv") || !dir.fileSize())
        {
            Log.verbose(F("MQTT: skipping %s (not a non-empty csv)." CR), fname.c_str());
            continue;
        }
        File file = dir.openFile("r");
        // Last complete line: read the tail of the file, drop trailing CR/LF, keep what follows the last CR/LF
        size_t tailLen = file.size() < 256 ? file.size() : 256;
        file.seek(tailLen, SeekEnd);
        String tail = file.readString();
        file.close();
        tail.trim();
        int cut = max(tail.lastIndexOf('\r'), tail.lastIndexOf('\n'));
        String last = tail.substring(cut + 1);

        // 0 date,1 name,2 angle,3 temp,4 battery,5 gravity,6 interval,7 rssi,8 temp unit
        String f[10];
        int n = 0, from = 0;
        for (unsigned i = 0; i <= last.length() && n < 10; i++)
        {
            if (i == last.length() || last[i] == ',')
            {
                f[n++] = last.substring(from, i);
                from = i + 1;
            }
        }
        if (n < 8 || f[1].length() == 0)
        {
            Log.warning(F("MQTT: %s unreadable (%d fields): '%s'" CR), fname.c_str(), n, last.c_str());
            continue;
        }

        String name = f[1];
        String id = safeName(name);
        String stateTopic = String(config.mqtt.topic) + "/" + id + "/state";
        const char *unit = (f[8] == "F") ? "°F" : "°C";

        if (config.mqtt.hadiscovery && announced.indexOf("|" + id + "|") < 0)
        {
            announce(name, stateTopic, unit);
            announced += "|" + id + "|";
        }

        JsonDocument p;
        p["name"] = name;
        p["angle"] = f[2].toFloat();
        p["temperature"] = f[3].toFloat();
        p["temp_units"] = (f[8] == "F") ? "F" : "C";
        p["battery"] = f[4].toFloat();
        p["gravity"] = f[5].toFloat();
        p["interval"] = f[6].toInt();
        p["rssi"] = f[7].toInt();
        String json;
        serializeJson(p, json);
        if (mqttClient.publish(stateTopic.c_str(), json.c_str(), true))
            Log.notice(F("MQTT published %s." CR), stateTopic.c_str());
        else
            Log.error(F("MQTT publish to %s failed." CR), stateTopic.c_str());
        mqttClient.loop();
        wdt_reset();
    }
}
