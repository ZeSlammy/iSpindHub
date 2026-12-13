#include "web.h"
#include "resetreasons.h"
AsyncWebServer server(80);

const char *build() { return stringify(PIO_SRC_REV); }
const char *branch() { return stringify(PIO_SRC_BRH); }
const char *version() { return stringify(PIO_SRC_TAG); }

void initWebServer()
{
    setRegPageAliases();
    setActionPageHandlers();
    setJsonHandlers();
    setSettingsAliases();
    server.onNotFound([](AsyncWebServerRequest *request) {
        Log.verbose(F("Serving 404." CR));
        request->send(404, F("text/plain"), F("404: File not found."));
    });

    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");

    server.begin();

    Log.notice(F("Async HTTP server started on port 80" CR));
}

void setRegPageAliases()
{
    // Regular page aliases

    server.serveStatic("/", LittleFS, "/").setDefaultFile("index.htm").setCacheControl("max-age=600");
    server.serveStatic("/index.htm", LittleFS, "/").setDefaultFile("index.htm").setCacheControl("max-age=600");
    server.serveStatic("/about/", LittleFS, "/").setDefaultFile("about.htm").setCacheControl("max-age=600");
    server.serveStatic("/help/", LittleFS, "/").setDefaultFile("help.htm").setCacheControl("max-age=600");
    server.serveStatic("/settings/", LittleFS, "/").setDefaultFile("settings.htm").setCacheControl("max-age=600");
    server.serveStatic("/wifi/", LittleFS, "/").setDefaultFile("wifi.htm").setCacheControl("max-age=600");
}
void setActionPageHandlers()
{
    server.on("/wifi2/", HTTP_GET, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing /wifi2/." CR));
        request->send(LittleFS, "/wifi2.htm");
        resetWifi(); // Wipe settings, reset controller
    });

}
void setJsonHandlers()
{
        server.on("/ispindel", HTTP_POST, [](AsyncWebServerRequest *request) {
        // Used to handle the json coming from iSpindel
         }, NULL, [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
            //for (size_t i = 0; i < len; i++) {
            //    Serial.write(data[i]);
            //}

            StaticJsonDocument<300> jdoc;
            DeserializationError error = deserializeJson(jdoc, (const char*)data);
            Log.verbose(F("Parsing json from ispindel.\n"));
            if (!error) {
                int data_size = jdoc.size();
                const char* name = jdoc["name"];
                float angle = jdoc["angle"];
                const char* t_unit = jdoc["temp_units"];
                float temp = jdoc["temperature"];
                float battery = jdoc["battery"];
                
                // Build and open file
                String fname = String("/data/") + String(name) + String(".csv");
                //Serial.println(fname);
                File iSpindLog = LittleFS.open(fname, "a");    
                iSpindLog.print(getDTS());
                iSpindLog.print(",");
                iSpindLog.print(name);
                iSpindLog.print(",");
                iSpindLog.print(angle,4);
                iSpindLog.print(",");
                iSpindLog.print(temp,2);
                iSpindLog.print(",");
                iSpindLog.print(battery,4);
                
                // Check latest data Vs current TODO
                if (data_size > 5){
                    float gravity = jdoc["gravity"];
                    iSpindLog.print(",");
                    iSpindLog.print(gravity,4);
                    float interval = jdoc["interval"];
                    iSpindLog.print(",");
                    iSpindLog.print(interval,1);
                    float rssi = jdoc["RSSI"];
                    iSpindLog.print(",");
                    iSpindLog.print(rssi,1);
                    iSpindLog.print(",");
                    iSpindLog.print(t_unit);
                    iSpindLog.print(",");
                    iSpindLog.print("\r");
                    iSpindLog.close();
                }
                else{
                    iSpindLog.print(",");
                    iSpindLog.print(",");
                    iSpindLog.print(",");
                    iSpindLog.print(",");
                    iSpindLog.print(t_unit);
                    iSpindLog.print(",");
                    iSpindLog.print("\r");
                    iSpindLog.close();
                }
                
                request->send(200, "text/plain", "");
            } else {
            Log.verbose(F("deserializeJson() failed: "));
            Log.verbose(error.f_str());
            request->send(404, "text/plain", "");
            }
    });
        server.on("/iSpindInfo/", HTTP_GET, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Sending /iSpindInfo/." CR));

        Dir dir = openDir("/data");
        String file_info = "{";
        while (dir.next()) {
            String f_name = dir.fileName();
            if(dir.fileSize()) {
                File file = dir.openFile("r");
#ifdef ESP32
                time_t cr = 0; // creation time not available on ESP32 LittleFS
#else
                time_t cr = file.getCreationTime();
#endif
                time_t lw = file.getLastWrite();
                //Get Last Readings
                String temp = file.readStringUntil('\r');
                int line_len = temp.length() + 1;
                int file_size = file.size();
                if (line_len <= 1 || file_size < line_len) {
                    // File has no complete row yet — skip to avoid seek underflow
                    file.close();
                    continue;
                }
                float num_line = file_size / line_len;
                seekFromEnd(file, line_len);
                String lastData  = file.readString();
                //String lastData = get_last_value(file.readString());
                //Serial.println(iSpinData);
                file.close();
                //Store Name
                file_info+= "\"" + f_name+ "\"";
                file_info+= ": { \"created\":\"";
                struct tm * tmstruct = localtime(&cr);
                char t_format[64];
                snprintf(t_format, sizeof(t_format), "%d-%02d-%02d %02d:%02d:%02d", (tmstruct->tm_year) + 1900, (tmstruct->tm_mon) + 1, tmstruct->tm_mday, tmstruct->tm_hour, tmstruct->tm_min, tmstruct->tm_sec);
                //store creation date
                file_info+=String(t_format);
                tmstruct = localtime(&lw);
                sprintf(t_format,"%d-%02d-%02d %02d:%02d:%02d", (tmstruct->tm_year) + 1900, (tmstruct->tm_mon) + 1, tmstruct->tm_mday, tmstruct->tm_hour, tmstruct->tm_min, tmstruct->tm_sec);
                file_info+= "\", \"last_updated\":\"";
                //store last updated
                file_info+= String(t_format);
                // store file size
                file_info+= "\", \"file_size\":\"";
                file_info+=String(file_size);
                // store number of lines
                file_info+= "\", \"lines_number\":\"";
                file_info+=String(int(num_line));
                //Store Last Readings
                int str_len = lastData.length() +1;
                int count = 0;
                int idx;
                int mov_idx = 0;
                String array_data[10] = {};
                for (idx = 0; idx <= str_len; idx++)
                {
                    if (lastData[idx] == ',')
                    {   //splitData[count] = lastData.substring(mov_idx,idx-1);
                    array_data[count] = lastData.substring(mov_idx,idx);
                    mov_idx = idx+1;
                    count++;
                    }
                }
                file_info+="\", \"SG\":\"";
                file_info+=array_data[5];
                file_info+="\", \"T\":\"";
                file_info+=array_data[3] + " °" + array_data[8];
                file_info+="\", \"B\":\"";
                file_info+=array_data[4];
                file_info+="\", \"RSSI\":\"";
                file_info+=array_data[7];
                file_info+="\", \"Angle\":\"";
                file_info+=array_data[2];
                file_info+= "\"},";
            }
        }
        int size_info = file_info.length()-1;
        file_info.remove(size_info,1);
        file_info+= "}";
        request->send(200, F("application/json"), file_info);
    });
    // Note: no bare-path (no trailing slash) redirects here.
    // ESPAsyncWebServer canHandle() uses prefix matching: server.on("/foo")
    // matches /foo, /foo/, /foo//, etc., causing an infinite redirect loop
    // when the redirect handler is registered before the actual handler.

    server.on("/templates/", HTTP_GET, [](AsyncWebServerRequest *request) {
        // List available screen templates (filenames without .json extension)
        String json = "[";
        bool first = true;
        Dir dir = openDir("/data/templates");
        while (dir.next()) {
            String fn = dir.fileName();
            if (fn.endsWith(".json")) {
                if (!first) json += ",";
                fn.remove(fn.length() - 5);
                json += "\"" + fn + "\"";
                first = false;
            }
        }
        json += "]";
        request->send(200, F("application/json"), json);
    });

    server.on("/resetreason/", HTTP_GET, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Sending /resetreason/." CR));
#ifdef ESP32
        unsigned int reset = (unsigned int)esp_reset_reason();
#else
        rst_info *_reset = ESP.getResetInfoPtr();
        unsigned int reset = (unsigned int)(*_reset).reason;
#endif
        if (reset >= RESET_REASON_COUNT)
            reset = 0;
        char buf[256];
        snprintf(buf, sizeof(buf),
            "{\"r\":{\"reason\":\"%s\",\"description\":\"%s\"}}",
            resetReason[reset], resetDescription[reset]);
        request->send(200, F("text/plain"), buf);
    });

    server.on("/heap/", HTTP_GET, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Sending /heap/." CR));
        uint32_t free;
        uint16_t max;
        uint8_t frag;
#ifdef ESP32
        free = ESP.getFreeHeap();
        max = ESP.getMaxAllocHeap();
        frag = 100 - (free ? (max * 100 / free) : 0);
#else
        ESP.getHeapStats(&free, &max, &frag);
#endif
        char buf[80];
        snprintf(buf, sizeof(buf),
            "{\"h\":{\"free\":%u,\"max\":%u,\"frag\":%u}}", free, max, frag);
        request->send(200, F("text/plain"), buf);
    });

    server.on("/uptime/", HTTP_GET, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Sending /uptime/." CR));
        char buf[96];
        snprintf(buf, sizeof(buf),
            "{\"u\":{\"days\":%d,\"hours\":%d,\"minutes\":%d,\"seconds\":%d,\"millis\":%d}}",
            uptimeDays(), uptimeHours(), uptimeMinutes(), uptimeSeconds(), uptimeMillis());
        request->send(200, F("text/plain"), buf);
    });

        server.on("/thisVersion/", HTTP_GET, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Serving /thisVersion/." CR));
        char buf[160];
        snprintf(buf, sizeof(buf),
            "{\n  \"version\": \"%s\",\n  \"branch\": \"%s\",\n  \"build\": \"%s\"\n}",
            version(), branch(), build());
        request->send(200, F("application/json"), buf);
    });


        server.on("/config/", HTTP_GET, [](AsyncWebServerRequest *request) {
        // Used to provide the Config json
        // JsonDocument (heap malloc) must NOT be used here — this handler runs
        // in AsyncWebServer's ISR context and umm_malloc is not reentrant.
        // Use snprintf into a stack buffer instead.
        Log.verbose(F("Serving /config/." CR));
        char buf[1400];
        snprintf(buf, sizeof(buf),
            "{"
            "\"hostname\":\"%s\","
            "\"ispindhub\":{\"name\":\"%s\",\"TZ\":\"%s\",\"dst_offset\":%d,\"screen_template\":\"%s\"},"
            "\"apconfig\":{\"ssid\":\"%s\",\"passphrase\":\"%s\"},"
            "\"urltarget\":{\"url\":\"%s\",\"freq\":%d,\"update\":%s},"
            "\"bpiless\":{\"url\":\"%s\",\"freq\":%d,\"update\":%s},"
            "\"fermentrack\":{\"url\":\"%s\",\"freq\":%d,\"update\":%s},"
            "\"brewersfriend\":{\"channel\":%d,\"key\":\"%s\",\"freq\":%d,\"update\":%s},"
            "\"brewfather\":{\"channel\":%d,\"key\":\"%s\",\"freq\":%d,\"update\":%s},"
            "\"bierbot\":{\"channel\":%d,\"key\":\"%s\",\"freq\":%d,\"update\":%s}"
            "}",
            config.hostname,
            config.ispindhub.name, config.ispindhub.TZ, config.ispindhub.dst_offset, config.ispindhub.screen_template,
            config.apconfig.ssid, config.apconfig.passphrase,
            config.urltarget.url, config.urltarget.freq, config.urltarget.update ? "true" : "false",
            config.bpiless.url, config.bpiless.freq, config.bpiless.update ? "true" : "false",
            config.fermentrack.url, config.fermentrack.freq, config.fermentrack.update ? "true" : "false",
            config.brewersfriend.channel, config.brewersfriend.key, config.brewersfriend.freq, config.brewersfriend.update ? "true" : "false",
            config.brewfather.channel, config.brewfather.key, config.brewfather.freq, config.brewfather.update ? "true" : "false",
            config.bierbot.channel, config.bierbot.key, config.bierbot.freq, config.bierbot.update ? "true" : "false"
        );
        request->send(200, F("application/json"), buf);
    });
};


void setSettingsAliases()
{
    server.on("/settings/ispindhub/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/ispindhub/." CR));
        if (handleiSpindHubPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/ispindhub/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/ispindhub/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });
    server.on("/download", HTTP_GET, [](AsyncWebServerRequest *request){
            Log.verbose(F("On arrive dans le Download" CR));
            if (request->hasParam("file")){
                //request->send(LittleFS, "/data/" +  request->getParam("file")->value(), "text/plain", true);
                String fn = "data/" + request->getParam("file")->value();
                //request->send(LittleFS, fn, String(), true);
                request->send(LittleFS, fn, "text/plain");
                

            }
            request->send(404, F("text/plain"), F("File Not Found."));
    });
    server.on("/file_delete", HTTP_GET, [](AsyncWebServerRequest *request){
            Log.verbose(F("On arrive dans le File Delete" CR));
            if (request->hasParam("file")){
                String file_name;
                file_name = request->getParam("file")->value();
                file_name = "/data/" + file_name;
                LittleFS.remove(file_name);

            }
            //request->send(404, F("text/plain"), F("File Not Found."));
            request->redirect("/index.htm");
    });
    
    server.on("/settings/urltarget/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/urltarget/." CR));
        if (handleURLTargetPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/urltarget/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/tapcontrol/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });
    
    server.on("/settings/bpilesstarget/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/bpilesstarget/." CR));
        if (handleBPiLessPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/bpilesstarget/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/tapcontrol/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });


    server.on("/settings/brewfathertarget/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/brewersfriendtarget/." CR));
        if (handleBrewfatherTargetPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/brewfathertarget/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/brewersfriendtarget/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });

    server.on("/settings/apconfig/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/apconfig/." CR));
        if (handleApConfigPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/apconfig/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/apconfig/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });

    server.on("/settings/fermentracktarget/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/fermentracktarget/." CR));
        if (handleFermentrackPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/fermentracktarget/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/fermentracktarget/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });

    server.on("/settings/bierbottarget/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/bierbottarget/." CR));
        if (handleBierBotPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/bierbottarget/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/bierbottarget/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });

    server.on("/config/mqtt/", HTTP_GET, [](AsyncWebServerRequest *request) {
        // Stack buffer on purpose, see /config/
        char buf[400];
        snprintf(buf, sizeof(buf),
            "{\"host\":\"%s\",\"port\":%d,\"user\":\"%s\",\"pass\":\"%s\",\"topic\":\"%s\",\"hadiscovery\":%s,\"freq\":%d}",
            config.mqtt.host, config.mqtt.port, config.mqtt.user, config.mqtt.pass, config.mqtt.topic,
            config.mqtt.hadiscovery ? "true" : "false", config.mqtt.freq);
        request->send(200, F("application/json"), buf);
    });

    server.on("/settings/mqtt/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/mqtt/." CR));
        if (handleMqttPost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/mqtt/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        request->send(405, F("text/plain"), F("Method not allowed."));
    });

    server.on("/settings/template/", HTTP_POST, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Processing post to /settings/template/." CR));
        if (handleTemplatePost(request))
        {
            request->send(200, F("text/plain"), F("Ok"));
        }
        else
        {
            request->send(500, F("text/plain"), F("Unable to process data"));
        }
    });

    server.on("/settings/template/", HTTP_ANY, [](AsyncWebServerRequest *request) {
        Log.verbose(F("Invalid method to /settings/template/." CR));
        request->send(405, F("text/plain"), F("Method not allowed."));
    });

    server.on("/templates/upload/", HTTP_POST,
        [](AsyncWebServerRequest *request) {
            request->send(200, F("text/plain"), F("Ok"));
        },
        handleTemplateUpload
    );

}
bool handleURLTargetPost(AsyncWebServerRequest *request) // Handle URL Target Post
{
    // Loop through all parameters
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            // Process any p->name().c_str() / p->value().c_str() pairs
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);

            // URL Target settings
            //
            if (strcmp(name, "urltargeturl") == 0) // Change Target URL
            {
                if (strlen(value) == 0)
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied.  Disabling Url Target." CR), name, value);
                    strlcpy(config.urltarget.url, value, sizeof(config.urltarget.url));
                }
                else if ((strlen(value) < 3) || (strlen(value) > 128))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.urltarget.url, value, sizeof(config.urltarget.url));
                }
            }
            if (strcmp(name, "urlfreq") == 0) // Change Target URL frequency
            {
                if ((atoi(value) < 1) || (atoi(value) > 60))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    config.urltarget.freq = atoi(value);
                    config.urltarget.update = true;
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save tap configuration data." CR));
        return false;
    }
}

bool handleiSpindHubPost(AsyncWebServerRequest *request) // Handle controller settings
{
    // Loop through all parameters
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            // Process any p->name().c_str() / p->value().c_str() pairs
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);

            // iSpindHub settings
            //
            if (strcmp(name, "ispindhubname") == 0) // Set iSpindHub name & Network BroadCast
            {
                if ((strlen(value) < 3) || (strlen(value) > 32))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not valid." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.ispindhub.name, value, sizeof(config.ispindhub.name));
                }
            }
            if (strcmp(name, "ispindhubTZ") == 0) // Set iSpindHub TimeZone
            {
                if ((strlen(value) < 3) || (strlen(value) > 32))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not valid." CR), name, value);
                }
                else
                {
                    strlcpy(config.ispindhub.TZ, value, sizeof(config.ispindhub.TZ));
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    //ESP.restart();
                }
            }
            if (strcmp(name, "ispindhubDST") == 0) // Set iSpindHub DST offset
            {
                if ((atoi(value) < 0) || (atoi(value) > 2))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not valid." CR), name, value);
                }
                else
                {
                    config.ispindhub.dst_offset = atoi(value);
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save iSpindHub configuration data." CR));
        return false;
    }
}



bool handleBrewfatherTargetPost(AsyncWebServerRequest *request) // Handle Brewfather Target Post
{
    // Loop through all parameters
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            // Process any p->name().c_str() / p->value().c_str() pairs
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);

            // Brewer's Friend target settings
            //
            if (strcmp(name, "brewfatherkey") == 0) // Change Brewfather key
            {
                if (strlen(value) == 0)
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied. Disabling Brewfather target." CR), name, value);
                    strlcpy(config.brewfather.key, value, sizeof(config.brewfather.key));
                }
                else if ((strlen(value) < 10) || (strlen(value) > 64))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.brewfather.key, value, sizeof(config.brewfather.key));
                }
            }
            if (strcmp(name, "brewfatherfreq") == 0) // Change Brewfather frequency
            {
                //if ((atoi(value) < 15) || (atoi(value) > 120))
                if ((atoi(value) < 2) || (atoi(value) > 120))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    config.brewfather.freq = atoi(value);
                    config.brewfather.update = true;
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save tap configuration data." CR));
        return false;
    }
}

bool handleBPiLessPost(AsyncWebServerRequest *request) // Handle URL Target Post
{
    // Loop through all parameters
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            // Process any p->name().c_str() / p->value().c_str() pairs
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);

            // URL Target settings
            //
            if (strcmp(name, "BPiLessurl") == 0) // Change Target URL
            {
                if (strlen(value) == 0)
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied.  Disabling Url Target." CR), name, value);
                    strlcpy(config.bpiless.url, value, sizeof(config.bpiless.url));
                }
                else if ((strlen(value) < 3) || (strlen(value) > 128))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.urltarget.url, value, sizeof(config.urltarget.url));
                }
            }
            if (strcmp(name, "BPiLessfreq") == 0) // Change Target URL frequency
            {
                if ((atoi(value) < 1) || (atoi(value) > 60))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    config.bpiless.freq = atoi(value);
                    config.bpiless.update = true;
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save BPiless configuration data." CR));
        return false;
    }
}

bool handleApConfigPost(AsyncWebServerRequest *request) // Handle AP Config Post
{
    // Loop through all parameters
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            // Process any p->name().c_str() / p->value().c_str() pairs
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);

            if (strcmp(name, "apssid") == 0) // Change AP SSID
            {
                if ((strlen(value) < 3) || (strlen(value) > 32))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.apconfig.ssid, value, sizeof(config.apconfig.ssid));
                }
            }
            if (strcmp(name, "appassphrase") == 0) // Change AP passphrase
            {
                if (strlen(value) == 0)
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied. Open AP." CR), name, value);
                    strlcpy(config.apconfig.passphrase, value, sizeof(config.apconfig.passphrase));
                }
                else if ((strlen(value) < 8) || (strlen(value) > 63))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.apconfig.passphrase, value, sizeof(config.apconfig.passphrase));
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save AP configuration data." CR));
        return false;
    }
}

bool handleFermentrackPost(AsyncWebServerRequest *request) // Handle Fermentrack Target Post
{
    // Loop through all parameters
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            // Process any p->name().c_str() / p->value().c_str() pairs
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);

            if (strcmp(name, "fermentrackurl") == 0) // Change Fermentrack URL
            {
                if (strlen(value) == 0)
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied. Disabling Fermentrack target." CR), name, value);
                    strlcpy(config.fermentrack.url, value, sizeof(config.fermentrack.url));
                }
                else if ((strlen(value) < 3) || (strlen(value) > 128))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.fermentrack.url, value, sizeof(config.fermentrack.url));
                }
            }
            if (strcmp(name, "fermentrackfreq") == 0) // Change Fermentrack frequency
            {
                if ((atoi(value) < 1) || (atoi(value) > 60))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    config.fermentrack.freq = atoi(value);
                    config.fermentrack.update = true;
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save Fermentrack configuration data." CR));
        return false;
    }
}

bool handleBierBotPost(AsyncWebServerRequest *request) // Handle BierBot Target Post
{
    // Loop through all parameters
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            // Process any p->name().c_str() / p->value().c_str() pairs
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);

            if (strcmp(name, "bierbotkey") == 0) // Change BierBot key
            {
                if (strlen(value) == 0)
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied. Disabling BierBot target." CR), name, value);
                    strlcpy(config.bierbot.key, value, sizeof(config.bierbot.key));
                }
                else if ((strlen(value) < 10) || (strlen(value) > 64))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    strlcpy(config.bierbot.key, value, sizeof(config.bierbot.key));
                }
            }
            if (strcmp(name, "bierbotfreq") == 0) // Change BierBot frequency
            {
                if ((atoi(value) < 2) || (atoi(value) > 120))
                {
                    Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
                }
                else
                {
                    Log.notice(F("Settings update, [%s]:(%s) applied." CR), name, value);
                    config.bierbot.freq = atoi(value);
                    config.bierbot.update = true;
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save BierBot configuration data." CR));
        return false;
    }
}

bool handleMqttPost(AsyncWebServerRequest *request) // Handle MQTT Post
{
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (!p->isPost())
            continue;
        const char *name = p->name().c_str();
        const char *value = p->value().c_str();
        if (strcmp(name, "mqtthost") == 0)
        {
            strlcpy(config.mqtt.host, value, sizeof(config.mqtt.host));
        }
        else if (strcmp(name, "mqttport") == 0)
        {
            int port = atoi(value);
            if (port > 0 && port < 65536)
                config.mqtt.port = port;
        }
        else if (strcmp(name, "mqttuser") == 0)
        {
            strlcpy(config.mqtt.user, value, sizeof(config.mqtt.user));
        }
        else if (strcmp(name, "mqttpass") == 0)
        {
            strlcpy(config.mqtt.pass, value, sizeof(config.mqtt.pass));
        }
        else if (strcmp(name, "mqtttopic") == 0)
        {
            // No wildcards, no leading/trailing slash
            String t = value;
            if (t.length() > 0 && t.indexOf('#') < 0 && t.indexOf('+') < 0 && !t.startsWith("/") && !t.endsWith("/"))
                strlcpy(config.mqtt.topic, value, sizeof(config.mqtt.topic));
            else
                Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
        }
        else if (strcmp(name, "mqtthadiscovery") == 0)
        {
            config.mqtt.hadiscovery = (strcmp(value, "true") == 0);
        }
        else if (strcmp(name, "mqttfreq") == 0)
        {
            int f = atoi(value);
            if (f >= 1 && f <= 120)
            {
                config.mqtt.freq = f;
                config.mqtt.update = true;
            }
            else
                Log.warning(F("Settings update error, [%s]:(%s) not applied." CR), name, value);
        }
    }
    mqttConfigChanged();
    if (saveConfig())
    {
        return true;
    }
    Log.error(F("Error: Unable to save MQTT configuration data." CR));
    return false;
}

bool handleTemplatePost(AsyncWebServerRequest *request)
{
    int params = request->params();
    for (int i = 0; i < params; i++)
    {
        AsyncWebParameter *p = request->getParam(i);
        if (p->isPost())
        {
            const char *name = p->name().c_str();
            const char *value = p->value().c_str();
            Log.verbose(F("Processing [%s]:(%s) pair." CR), name, value);
            if (strcmp(name, "screentemplate") == 0)
            {
                if (strlen(value) > 0 && strlen(value) <= 31)
                {
                    strlcpy(config.ispindhub.screen_template, value, sizeof(config.ispindhub.screen_template));
                    Log.notice(F("Settings update, screen template set to: %s" CR), value);
                }
            }
        }
    }
    if (saveConfig())
    {
        return true;
    }
    else
    {
        Log.error(F("Error: Unable to save template configuration data." CR));
        return false;
    }
}

static File s_templateUpload;

void handleTemplateUpload(AsyncWebServerRequest *request, const String& filename, size_t index, uint8_t *data, size_t len, bool final)
{
    if (index == 0)
    {
        String fn = filename;
        int sep = fn.lastIndexOf('/');
        if (sep >= 0) fn = fn.substring(sep + 1);
        if (!fn.endsWith(".json")) fn += ".json";
        Log.verbose(F("Template upload start: %s" CR), fn.c_str());
        s_templateUpload = LittleFS.open("/data/templates/" + fn, "w");
    }
    if (s_templateUpload)
    {
        s_templateUpload.write(data, len);
    }
    if (final && s_templateUpload)
    {
        Log.verbose(F("Template upload complete." CR));
        s_templateUpload.close();
    }
}

