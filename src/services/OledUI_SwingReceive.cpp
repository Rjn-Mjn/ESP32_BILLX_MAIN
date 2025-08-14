#include "OledUI_SwingReceive.h"
#include "models/All_bitmaps.h"

OledUI_SwingReceive::OledUI_SwingReceive()
{
    // constructor
}

OledUI_SwingReceive::~OledUI_SwingReceive()
{
    // destructor
}

// Implement other methods here
void OledUI_SwingReceive::showWaitingScreen(Adafruit_SSD1306 *d)
{
    d->setTextSize(1);
    d->setCursor(32, 5);
    d->print("<<WELCOME>>");
    d->setCursor(12, 22);
    d->print("Waiting for");
    d->setTextSize(3);
    d->setCursor(12, 34);
    d->print("SIGNAL");

    // Draw base frame (maybe image_network_bits)
    d->drawBitmap(107, 34, image_network_bits, 15, 16, SSD1306_WHITE);
    d->display();

    // call animation effect here directly
    drawNetworkSignalAnimation(d);
    // delay(1000);
}

void OledUI_SwingReceive::drawNetworkSignalAnimation(Adafruit_SSD1306 *d)
{
    const uint8_t *icons[] = {
        image_network_bits,
        image_network_1_bar_bits,
        image_network_2_bars_bits,
        image_network_3_bars_bits,
        image_network_4_bars_bits,
    };

    for (int i = 0; i < 5; i++)
    {
        d->fillRect(107, 34, 15, 16, SSD1306_BLACK);
        d->drawBitmap(107, 34, icons[i], 15, 16, SSD1306_WHITE);
        d->display();
        delay(400);
    }
}

void OledUI_SwingReceive::connectedScreen(Adafruit_SSD1306 *d)
{
    d->setTextSize(1);
    d->setCursor(8, 5);
    d->print("<<SIGNAL RECEIVED>>");
    d->setCursor(12, 22);
    d->print("Scan your");
    d->setTextSize(3);
    d->setCursor(12, 34);
    d->print("CARD");

    // Draw base frame (maybe image_network_bits)
    d->drawBitmap(91, 30, image_hourglass0_bits, 24, 24, SSD1306_WHITE);
    d->display();

    // call animation effect here directly
    // drawHourGlassAnimation(d);
    // delay(1000);
}

void OledUI_SwingReceive::drawHourGlassAnimation(Adafruit_SSD1306 *d)
{
    const uint8_t *icons[] = {
        image_hourglass0_bits,
        image_hourglass1_bits,
        image_hourglass2_bits,
        image_hourglass3_bits,
        image_hourglass4_bits,
        image_hourglass5_bits,
        image_hourglass6_bits,
    };

    for (int i = 0; i < 5; i++)
    {
        d->fillRect(107, 34, 15, 16, SSD1306_BLACK);
        d->drawBitmap(91, 30, icons[i], 24, 24, SSD1306_WHITE);
        d->display();
        delay(400);
    }
}

void OledUI_SwingReceive::hourglassTask(void *pvParameters)
{
    Adafruit_SSD1306 *d = (Adafruit_SSD1306 *)pvParameters;

    const uint8_t *icons[] = {
        image_hourglass0_bits,
        image_hourglass1_bits,
        image_hourglass2_bits,
        image_hourglass3_bits,
        image_hourglass4_bits,
        image_hourglass5_bits,
        image_hourglass6_bits,
    };

    while (1)
    {
        for (int i = 0; i < 7; i++)
        {
            d->fillRect(91, 30, 24, 24, SSD1306_BLACK);
            d->drawBitmap(91, 30, icons[i], 24, 24, SSD1306_WHITE);
            d->display();
            vTaskDelay(300 / portTICK_PERIOD_MS);
        }
    }

    // vTaskDelete(NULL); // nếu muốn kết thúc task sau 1 lần
}
