#ifndef OLEDUI_H
#define OLEDUI_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WiFiManager.h>

class OledUI
{
public:
    OledUI();
    ~OledUI();

    static void wifiConnecting(Adafruit_SSD1306 *d, String name);
    struct WifiConnectParams
    {
        Adafruit_SSD1306 *display;
        String *ssidName; // ← dùng pointer để update sau
    };

    static void showPortalOnOled(Adafruit_SSD1306 *d);
    static void showConnectingTo(Adafruit_SSD1306 *d, const String &ssid);
    static void wifiManagerAutoConnecting(Adafruit_SSD1306 *d, String &ssid);
    static void StartingUp(Adafruit_SSD1306 *d);
    static void failedToConnect(Adafruit_SSD1306 *d);
    static void tryAgainAlertTask(void *pvParameters);
    static void drawTryAgainAnimation(Adafruit_SSD1306 *d);

private:
};

#endif // OLEDUI_H