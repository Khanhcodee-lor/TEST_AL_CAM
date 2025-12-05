#include "wifi_module.h"
#include <Arduino.h>

void init_wifi(const char *ssid, const char *password)
{
    WiFi.disconnect(true);
    delay(100);

    WiFi.begin(ssid, password);

    Serial.print("Connecting to WiFi");
    Serial.print(ssid);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }
    Serial.println("");
    Serial.println("WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
}