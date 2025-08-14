#include "OledUI.h"
#include "models/All_bitmaps.h"

#define SCREEN_WIDTH 128

OledUI::OledUI()
{
    // constructor
}

OledUI::~OledUI()
{
    // destructor
}

extern String currentTryingSSID;

// Implement other methods here
void OledUI::StartingUp(Adafruit_SSD1306 *d)
{
    d->clearDisplay();
    d->setTextSize(1);
    d->setTextColor(SSD1306_WHITE);
    d->setTextSize(2);
    d->setCursor(17, 1);
    d->print("STARTING");
    d->drawBitmap(40, 24, image_battery_17_bits, 48, 32, SSD1306_WHITE);
    d->display();
    delay(200);
    d->fillRect(40, 24, 48, 32, SSD1306_BLACK);
    d->drawBitmap(40, 24, image_battery_33_bits, 48, 32, SSD1306_WHITE);
    d->display();
    delay(200);
    d->fillRect(40, 24, 48, 32, SSD1306_BLACK);
    d->drawBitmap(40, 24, image_battery_67_bits, 48, 32, SSD1306_WHITE);
    d->display();
    delay(200);
    d->fillRect(40, 24, 48, 32, SSD1306_BLACK);
    d->drawBitmap(40, 24, image_battery_83_bits, 48, 32, SSD1306_WHITE);
    d->display();
    delay(200);
    d->fillRect(40, 24, 48, 32, SSD1306_BLACK);
    d->drawBitmap(40, 24, image_battery_full_bits, 48, 32, SSD1306_WHITE);
    d->display();
}

void OledUI::wifiConnecting(Adafruit_SSD1306 *d, String name)
{

    bool isConnected = false;
    d->setTextSize(1);
    d->clearDisplay();
    d->setCursor(7, 4);
    d->println("<<WIFI CONNECTING>>");
    d->setCursor(21, 23);
    d->print("Name:");
    d->setCursor(55, 23);
    d->print(name);
    Serial.println(name);
    d->setCursor(21, 35);
    d->print("Connecting");
    d->display();

    int count = 0;
    int i = 88;
    while (WiFi.status() != WL_CONNECTED && count < 4 && !isConnected)
    {
        delay(500);
        Serial.print(".");
        d->setCursor(i, 35);
        d->print(".");
        d->display();
        i += 5;
        count++;
        if (WiFi.status() == WL_CONNECTED)
        {
            isConnected = true;
        }
    }
}

void OledUI::showConnectingTo(Adafruit_SSD1306 *d, const String &ssid)
{
    bool isConnected = false;
    d->setTextSize(1);
    d->clearDisplay();
    d->setCursor(7, 4);
    d->println("<<WIFI CONNECTING>>");
    d->setCursor(21, 23);
    d->print("Name:");
    d->setCursor(55, 23);
    d->print(ssid);
    d->setCursor(21, 35);
    d->print("Connecting");
    d->display();

    int count = 0;
    int i = 88;
    while (WiFi.status() != WL_CONNECTED && count < 4 && !isConnected)
    {
        delay(500);
        Serial.print(".");
        d->setCursor(i, 35);
        d->print(".");
        d->display();
        i += 5;
        count++;
        if (WiFi.status() == WL_CONNECTED)
        {
            isConnected = true;
        }
    }
}

void OledUI::failedToConnect(Adafruit_SSD1306 *display)
{
    display->clearDisplay();

    // -- Phần static từ failedToConnect() --
    display->setTextSize(2);
    display->setTextWrap(false);
    display->setCursor(5, 0);
    display->print("!!FAILED!!");

    display->setTextSize(1);
    display->setCursor(9, 19);
    display->print("Cannot access");

    display->setTextSize(3);
    display->setCursor(8, 30);
    display->print("WIFI");

    display->drawBitmap(89, 32, image_wifi_not_connected_bits, 19, 16, SSD1306_WHITE);
}

void OledUI::tryAgainAlertTask(void *parameter)
{
    Adafruit_SSD1306 *display = static_cast<Adafruit_SSD1306 *>(parameter);
    String message = "Please try again!";
    int16_t x = display->width(); // bắt đầu từ mép phải
    int yScroll = 55;
    int textWidth = message.length() * 6;

    for (;;)
    {
        display->clearDisplay();

        // -- Phần static từ failedToConnect() --
        display->setTextSize(2);
        display->setTextWrap(false);
        display->setCursor(5, 0);
        display->print("!!FAILED!!");

        display->setTextSize(1);
        display->setCursor(9, 19);
        display->print("Cannot access");

        display->setTextSize(3);
        display->setCursor(8, 30);
        display->print("WIFI");

        display->drawBitmap(89, 32, image_wifi_not_connected_bits, 19, 16, SSD1306_WHITE);

        // -- Dòng chạy: "Please try again!" --
        display->setTextSize(1);
        display->setCursor(x, yScroll);
        display->print(message);

        display->display();

        x -= 2; // tốc độ chạy
        if (x < -textWidth)
        {
            x = display->width();
        }

        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

void OledUI::wifiManagerAutoConnecting(Adafruit_SSD1306 *d, String &ssid)
{
    d->clearDisplay();
    d->setTextSize(1);
    d->setCursor(7, 4);
    d->println("<<AUTO CONNECT>>");

    d->setCursor(0, 18);
    d->print("Connecting to:");
    d->setCursor(85, 18);
    d->print(ssid); // tên WiFi đang kết nối

    d->setCursor(21, 40);
    d->print("Connecting");
    d->display();

    int dotCount = 0;
    int maxDots = 5;
    int i = 21 + strlen("Connecting") * 6;

    while (WiFi.status() != WL_CONNECTED && dotCount < 20) // đợi tối đa ~10s
    {
        delay(500);
        Serial.print(".");

        d->setCursor(i + (dotCount % maxDots) * 5, 40);
        d->print(".");
        d->display();

        dotCount++;
        if (dotCount % maxDots == 0)
        {
            d->fillRect(i, 40, maxDots * 5, 8, BLACK); // xóa dấu chấm sau mỗi 5 lần
        }
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("\n[WiFi] AutoConnect thành công!");
        d->clearDisplay();
        d->setTextSize(1);
        d->setCursor(0, 20);
        d->print("WiFi Connected!");
        d->setCursor(0, 30);
        d->print("IP: ");
        d->print(WiFi.localIP());
        d->display();
        delay(1500);
    }
    else
    {
        Serial.println("\n[WiFi] AutoConnect thất bại!");
        d->clearDisplay();
        d->setTextSize(1);
        d->setCursor(0, 20);
        d->print("Connect failed...");
        d->display();
        delay(1500);
    }
}

void OledUI::showPortalOnOled(Adafruit_SSD1306 *d)
{
    d->clearDisplay();
    d->setTextSize(1);
    d->setCursor(14, 3);
    d->print("<<OPENED PORTAL>>");
    d->setCursor(4, 19);
    d->print("SSID: ");
    d->setCursor(7, 29);
    d->print("ESP32_Setup");
    d->drawBitmap(77, 16, image_NFC_dolphin_emulation_bits, 51, 64, SSD1306_WHITE);
    d->display();
}
