#include "OledUI_Attendance.h"
#include "models/All_bitmaps.h"

OledUI_Attendance::OledUI_Attendance()
{
    // constructor
}

OledUI_Attendance::~OledUI_Attendance()
{
    // destructor
}

// Implement other methods here
void OledUI_Attendance::showText(Adafruit_SSD1306 *d)
{
    // Serial.println("a");
    d->clearDisplay();
    d->setTextSize(1);
    d->setTextWrap(false);
    d->setCursor(32, 5);
    d->print("<<WELCOME>>");
    d->setTextSize(1);
    d->setCursor(12, 21);
    d->print("Scan your");
    d->setTextSize(3);
    d->setCursor(12, 33);
    d->print("CARD");
    d->drawBitmap(88, 23, image_calendar_bits, 30, 32, SSD1306_WHITE);
    d->display();
}
