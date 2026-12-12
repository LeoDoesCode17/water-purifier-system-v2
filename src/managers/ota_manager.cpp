#include "ota_manager.h"
#include <Arduino.h>
#include <ArduinoOTA.h>
#include "core/secrets.h"

namespace
{

    void onStartAction()
    {
        String type = (ArduinoOTA.getCommand() == U_FLASH) ? "firmware" : "filesystem";
        Serial.println("OTA start: " + type);

        // IMPORTANT!!! : reset all system to default
    }

    void onProgressAction(const unsigned int progress, const unsigned int total)
    {

        static uint8_t lastPercent = 255;
        uint8_t percent = progress * 100 / total;
        if (percent != lastPercent)
        {
            lastPercent = percent;
            Serial.printf("OTA progress: %u%%\n", percent);
        }
    }

    void onEndAction()
    {
        Serial.println("\nOTA finished, rebooting...");
    }

    void onErrorAction(const ota_error_t error)
    {
        Serial.printf("OTA error[%u]: ", error);
        if (error == OTA_AUTH_ERROR)
            Serial.println("Auth failed");
        else if (error == OTA_BEGIN_ERROR)
            Serial.println("Begin failed");
        else if (error == OTA_CONNECT_ERROR)
            Serial.println("Connect failed");
        else if (error == OTA_RECEIVE_ERROR)
            Serial.println("Receive failed");
        else if (error == OTA_END_ERROR)
            Serial.println("End failed");
    }

}
namespace ota_manager
{
    void initialize()
    {
        // ArduinoOTA.setHostname(secret::OTA_HOSTNAME);
        ArduinoOTA.setPassword(secret::OTA_PASSWORD);

        ArduinoOTA.onStart([]()
                           { onStartAction(); });

        ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                              { onProgressAction(progress, total); });

        ArduinoOTA.onEnd([]()
                         { onEndAction(); });

        ArduinoOTA.onError([](ota_error_t error)
                           { onErrorAction(error); });

        ArduinoOTA.begin();
        Serial.println("OTA ready");
    }

    void handle()
    {
        ArduinoOTA.handle(); // polling to the network on port 3232 (UDP packet event)
    }

}