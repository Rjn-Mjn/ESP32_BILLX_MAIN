#ifndef OLEDUI_ATTENDANCE_H
#define OLEDUI_ATTENDANCE_H

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class OledUI_Attendance
{
public:
    OledUI_Attendance();
    ~OledUI_Attendance();

    static void showText(Adafruit_SSD1306 *d);

private:
};

#endif // OLEDUI_ATTENDANCE_H