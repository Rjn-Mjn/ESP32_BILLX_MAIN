#ifndef OLEDUI_SWINGRECEIVE_H
#define OLEDUI_SWINGRECEIVE_H

#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include <WiFi.h>

class OledUI_SwingReceive
{
public:
    OledUI_SwingReceive();
    ~OledUI_SwingReceive();

    static void showWaitingScreen(Adafruit_SSD1306 *d);
    static void drawNetworkSignalAnimation(Adafruit_SSD1306 *d);
    static void connectedScreen(Adafruit_SSD1306 *d);
    static void drawHourGlassAnimation(Adafruit_SSD1306 *d);
    static void hourglassTask(void *pvParameters);

private:
};

#endif // OLEDUI_SWINGRECEIVE_H