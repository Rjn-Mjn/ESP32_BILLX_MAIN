#include <Wire.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_PN532.h>
#include <Adafruit_SSD1306.h>
#include <models/Connection.h>
#include "models/All_bitmaps.h"
#include "services/OledUI_Attendance.h"
#include "services/OledUI_SwingReceive.h"
#include "services/OledUI.h"
#include <WiFiManager.h>
#include <WiFiClient.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <vector>
#include <SPI.h>
#include <SD.h>

#define SDA_PIN 5
#define SCL_PIN 18
#define BUTTON_A_PIN 12 // GPIO của nút
#define BUTTON_B_PIN 4
#define BUZZER_PIN 2 // GPIO của buzzer

//=== Cấu hình máy đọc SD ===
#define SD_CS_PIN 21
#define SD_MOSI_PIN 23
#define SD_CLK_PIN 14
#define SD_MISO_PIN 19

// //=== Cấu hình màn hình OLED SSD1306 128x64 ===
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_PN532 nfc(SDA_PIN, SCL_PIN);

std::vector<Connection> Connections = {
    {"PTCD STAFFS", "fpoly@2022", IPAddress(10, 82, 64, 38), IPAddress(10, 82, 64, 1)},
    // {"Thaohome", "14715900", IPAddress(192, 168, 1, 150), IPAddress(192, 168, 1, 1)},
    {"PTCD STUDENTS", "fpoly@2022", IPAddress(10, 82, 64, 39), IPAddress(10, 82, 64, 1)},
};
IPAddress subnet(255, 255, 255, 0);
IPAddress dns(8, 8, 8, 8);

WiFiServer server(8888);
WiFiClient client;

unsigned long lastRender = 0;
bool firstTime1 = true;
bool firstTime2 = true;
bool firstTime3 = true;
bool firstTime4 = true;
bool portalTaskRunning = false;
bool hourGlassTaskRunning = false;

TaskHandle_t hourglassTaskHandle = NULL;
TaskHandle_t tryAgainAlertTaskHandle = NULL;
TaskHandle_t checkUDPDiscoveryTaskHandle = NULL;
TaskHandle_t portalTaskHandle = NULL;

enum Mode
{
  MODE_HELLO_WORLD,
  MODE_HELLO_LOVE,
  MODE_OPEN_PORTAL
};

Mode currentMode = MODE_HELLO_WORLD;
bool lastButtonAState = HIGH;
bool lastButtonBState = HIGH;
unsigned long lastDebounceTimeA = 0;
unsigned long lastDebounceTimeB = 0;
const unsigned long debounceDelay = 500;

// 👇 Đây là prototype của hàm checkButtonToggle()
void checkButtonToggle();
bool connectWifi();
void checkUDPDiscovery();
void checkUDPDiscoveryTask(void *parameter);
void startPortalTask(void *parameter);
void buttonTask(void *param);
void sendUIDTask(void *param);

bool cardDetected = false;
bool connected = false;

// TCP server IP + port
const char *serverIP = "27.75.93.31";
const uint16_t serverPort = 5000;

// UDP
WiFiUDP udp;
IPAddress multicastIP(239, 0, 0, 57); // bất kỳ IP multicast hợp lệ
const unsigned int multicastPort = 12345;
const int UDP_PORT = 4210;                           // Tuỳ chỉnh port
NTPClient timeClient(udp, "pool.ntp.org", 7 * 3600); // UTC+7

String currentTryingSSID = "";

WiFiManager wifiManager;
SPIClass spiSD(VSPI);

void setup()
{
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  WiFi.setSleep(false);

  for (byte address = 1; address < 127; ++address)
  {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0)
    {
      Serial.print("I2C device found at 0x");
      Serial.println(address, HEX);
      delay(10);
    }
  }

  // OLED Init
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println(F("OLED không kết nối được!"));
    while (1)
      ;
  }

  nfc.begin();
  if (!nfc.getFirmwareVersion())
  {

    // Serial.println("Không tìm thấy PN532");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Cannot find PN532");
    display.display();
    while (1)
      ;
  }
  nfc.SAMConfig();

  spiSD.begin(SD_CLK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);

  Serial.print("Đang khởi động thẻ SD...");
  if (!SD.begin(SD_CS_PIN, spiSD))
  {
    Serial.println("❌ KHÔNG thành công!");
    return;
  }

  pinMode(BUTTON_A_PIN, INPUT_PULLUP);
  pinMode(BUTTON_B_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  display.clearDisplay();
  OledUI::StartingUp(&display);

  delay(300);

  wifiManager.setConfigPortalTimeout(0); // không timeout
  wifiManager.setTimeout(60);            // timeout trong trường hợp cần

  extern Adafruit_SSD1306 display;
  wifiManager.setDisplay(&display);
  connected = wifiManager.autoConnect("ESP32_Setup", "BillX_FPT");

  if (!connected)
  {
    Serial.println("Failed to connect to WiFi!");
    OledUI::failedToConnect(&display);
    // Optionally: delay vô hạn hoặc restart
    while (true)
    {
      delay(1000);
    }
  }

  int timeout = 10;
  while (WiFi.localIP().toString() == "0.0.0.0" && timeout-- > 0)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.print("Trạng thái wifi: ");
  Serial.println(connected);
  Serial.println("\n✅ Connected. IP: " + WiFi.localIP().toString());
  Serial.print("ESP IP: ");
  Serial.println(WiFi.localIP());
  Serial.print("ESP Subnet: ");
  Serial.println(WiFi.subnetMask());
  Serial.print("ESP Gateway: ");
  Serial.println(WiFi.gatewayIP());
  Serial.print("Waiting for valid IP...");

  if (WiFi.localIP().toString() == "0.0.0.0")
  {
    Serial.println("❌ Still no IP assigned!");
    OledUI::failedToConnect(&display); // hoặc tuỳ chế độ tui đã support
    // Nếu cần, reset lại
    ESP.restart();
  }

  // Khởi động TCP Server
  server.begin();

  // Serial.println(WiFi.softAPIP()); // In IP của AP
  // Serial.println("STARTING UP");
  if (WiFi.status() == WL_CONNECTED)
  {
    udp.begin(UDP_PORT);
    Serial.println("UDP began");
  }
  timeClient.begin();
  timeClient.update();
  Serial.print("🎧Listening for UDP packets on port: ");
  Serial.println(UDP_PORT);

  // xTaskCreatePinnedToCore(
  //     checkUDPDiscoveryTask,
  //     "checkUDP",
  //     4096,
  //     &display,
  //     1,
  //     &checkUDPDiscoveryTaskHandle,
  //     1);

  xTaskCreatePinnedToCore(
      buttonTask,    // task function
      "Button Task", // name
      2048,          // stack size
      NULL,          // parameters
      1,             // priority
      NULL,          // task handle
      1              // core
  );
  // Ghi thử file test
  File file = SD.open("/test.txt", FILE_WRITE);
  if (file)
  {
    file.println("Xin chào từ ESP32 với chân custom ");
    file.close();
    Serial.println("Đã ghi file thành công!");
  }
  else
  {
    Serial.println("Không mở được file để ghi!");
  }

  // Đọc lại nội dung
  file = SD.open("/test.txt");
  if (file)
  {
    Serial.println("📄 Nội dung trong file:");
    while (file.available())
    {
      Serial.write(file.read());
    }
    file.close();
  }
  else
  {
    Serial.println("Không đọc được file!");
  }
}

void sendUID(String uid)
{
  if (WiFi.status() == WL_CONNECTED)
  {
    HTTPClient http;
    http.begin("http://27.75.93.31:3002/send-uid");
    http.addHeader("Content-Type", "application/json");

    String json = "{\"uid\":\"" + uid + "\"}";
    int httpResponseCode = http.POST(json);
    http.end();

    Serial.println("Sent UID to server, status: " + String(httpResponseCode));
  }
}

void loop()
{
  // checkUDPDiscovery();
  // if (millis() - lastRender > 300)
  // {

  //   lastRender = millis();
  //   checkButtonToggle();
  // }

  switch (currentMode)
  {
  case MODE_OPEN_PORTAL:
    if (!portalTaskRunning)
    {
      portalTaskRunning = true;
      xTaskCreatePinnedToCore(startPortalTask, "PortalTask", 8192, NULL, 1, &portalTaskHandle, 1);
    }

    OledUI::showPortalOnOled(&display);

    break;

  case MODE_HELLO_WORLD:
  {
    // Code hiển thị hello
    if (firstTime1)
    {

      Serial.println("[MODE] Hello World");
      firstTime1 = false;
      firstTime2 = true;
    }

    OledUI_Attendance::showText(&display);
    firstTime3 = true;

    // Xoá task nếu còn chạy
    if (tryAgainAlertTaskHandle != NULL)
    {
      Serial.println("[Task] Deleting tryAgainAlertTask (switching to HELLO_WORLD)");
      vTaskDelete(tryAgainAlertTaskHandle);
      tryAgainAlertTaskHandle = NULL;
      display.clearDisplay();
      display.display();
    }

    Serial.println("Chờ quét thẻ...");
    uint8_t uid[7];
    uint8_t uidLength;

    bool success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 200);

    if (success && uidLength > 0)
    {
      String uidString = "";
      char hexStr[3];
      for (int i = 0; i < uidLength; i++)
      {
        sprintf(hexStr, "%02X", uid[i]);
        uidString += hexStr;
      }
      uidString.toUpperCase();

      String *uidParam = new String(uidString);

      xTaskCreatePinnedToCore(
          sendUIDTask,
          "SendUIDTask",
          4096,
          uidParam, // truyền UID vào task
          1,
          NULL,
          1 // core 1
      );

      digitalWrite(BUZZER_PIN, HIGH);
      delay(300);
      digitalWrite(BUZZER_PIN, LOW);
      delay(100);
      digitalWrite(BUZZER_PIN, HIGH);
      delay(100);
      digitalWrite(BUZZER_PIN, LOW);

      Serial.println("[SCAN] UID: " + uidString);

      delay(1000);
    }

    break;
  }

  case MODE_HELLO_LOVE: // Code hiển thị love
    Serial.println("[SCAN] Start NFC scanning...");
    firstTime1 = true;

    Serial.println(firstTime2);
    if (firstTime2)
    {
      firstTime2 = false;
      display.clearDisplay();
      OledUI_SwingReceive::connectedScreen(&display);

      if (!hourGlassTaskRunning)
      {
        hourGlassTaskRunning = true;
        xTaskCreatePinnedToCore(
            OledUI_SwingReceive::hourglassTask,
            "HourglassAnim",
            4096,
            &display,
            1,
            &hourglassTaskHandle,
            1);
      }
    }
    Serial.println(firstTime2);

    uint8_t uid[7];
    uint8_t uidLength;

    bool success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 200);

    if (success && uidLength > 0)
    {
      String uidString = "";
      char hexStr[3];
      for (int i = 0; i < uidLength; i++)
      {
        sprintf(hexStr, "%02X", uid[i]);
        uidString += hexStr;
      }

      Serial.println("[SCAN] UID: " + uidString);

      digitalWrite(BUZZER_PIN, HIGH);
      delay(300);
      digitalWrite(BUZZER_PIN, LOW);
      delay(100);
      digitalWrite(BUZZER_PIN, HIGH);
      delay(100);
      digitalWrite(BUZZER_PIN, LOW);

      // client.println(uidString);
      sendUID(uidString);

      delay(200);
    }

    nfc.SAMConfig();
    break;
  }
}

void checkButtonToggle()
{
  bool readingA = digitalRead(BUTTON_A_PIN);
  bool readingB = digitalRead(BUTTON_B_PIN);

  // Nút A → Chuyển giữa MODE_HELLO_WORLD <-> MODE_HELLO_LOVE
  if (readingA == LOW && lastButtonAState == HIGH && millis() - lastDebounceTimeA > debounceDelay)
  {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);
    digitalWrite(BUZZER_PIN, LOW);
    lastDebounceTimeA = millis();
    if (currentMode == MODE_HELLO_WORLD)
    {
      if (tryAgainAlertTaskHandle != NULL)
      {
        vTaskDelete(tryAgainAlertTaskHandle);
        tryAgainAlertTaskHandle = NULL;
        display.clearDisplay();
        display.display();
      }
      currentMode = MODE_HELLO_LOVE;
    }
    else if (currentMode == MODE_HELLO_LOVE)
    {
      Serial.println("[Task] Deleting hourglassTask (UID read)");
      vTaskDelete(hourglassTaskHandle);
      hourglassTaskHandle = NULL;
      display.clearDisplay();
      hourGlassTaskRunning = false;
      currentMode = MODE_HELLO_WORLD;
    }
    else if (MODE_OPEN_PORTAL)
    {
      wifiManager.stopConfigPortal(); // 🛑 dừng portal thủ công
      currentMode = MODE_HELLO_WORLD;
      portalTaskRunning = false;
      portalTaskHandle = NULL;
    }
    display.clearDisplay();
    Serial.println("🔀 Chuyển chế độ bằng nút A");
  }
  lastButtonAState = readingA;

  // Nút B → Kích hoạt MODE_OPEN_PORTAL
  if (readingB == LOW && lastButtonBState == HIGH && millis() - lastDebounceTimeB > debounceDelay)
  {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);
    digitalWrite(BUZZER_PIN, LOW);
    if (currentMode != MODE_OPEN_PORTAL)
    {
      if (tryAgainAlertTaskHandle != NULL)
      {
        vTaskDelete(tryAgainAlertTaskHandle);
        tryAgainAlertTaskHandle = NULL;
        display.clearDisplay();
        display.display();
      }
      lastDebounceTimeB = millis();
      currentMode = MODE_OPEN_PORTAL;
      Serial.println("[Task] Deleting hourglassTask (UID read)");
      vTaskDelete(hourglassTaskHandle);
      hourglassTaskHandle = NULL;
      display.clearDisplay();
      hourGlassTaskRunning = false;
      Serial.println("🌐 Kích hoạt portal bằng nút B");
    }
    else
    {
      wifiManager.stopConfigPortal(); // 🛑 dừng portal thủ công
      currentMode = MODE_HELLO_WORLD;
      portalTaskRunning = false;
      portalTaskHandle = NULL;
    }
  }
  lastButtonBState = readingB;
}

void checkUDPDiscoveryTask(void *parameter)
{
  Adafruit_SSD1306 *display = static_cast<Adafruit_SSD1306 *>(parameter);
  while (true)
  {
    // Serial.println("Waiting");
    int packetSize;
    packetSize = udp.parsePacket();

    if (packetSize)
    {
      char packet[255];
      int len = udp.read(packet, 255);
      packet[len] = 0;

      Serial.print("Received packet: ");
      Serial.println(packet);
      Serial.print("From IP: ");
      Serial.println(udp.remoteIP());

      if (strcmp(packet, "DISCOVER_ESP32") == 0)
      {
        String response = WiFi.localIP().toString();
        udp.beginPacket(udp.remoteIP(), udp.remotePort());
        udp.write((const uint8_t *)response.c_str(), response.length()); // Gửi IP của ESP về lại Swing

        udp.endPacket();

        Serial.println("📤 Responded to discovery request.");
      }
    }
  }
}

void startPortalTask(void *param)
{
  // showPortalOnOled();                      // ← gọi cái hàm hiện portal tui bạn đã có
  wifiManager.setConfigPortalTimeout(180); // timeout sau 3 phút
  wifiManager.startConfigPortal("ESP32_Setup", "BillX_FPT");
  currentMode = MODE_HELLO_WORLD; // quay lại mode chính sau khi xong
  vTaskDelete(NULL);              // huỷ task sau khi chạy xong
}

void buttonTask(void *param)
{
  while (true)
  {
    checkButtonToggle();                // 👈 Gọi hàm của bạn
    vTaskDelay(0 / portTICK_PERIOD_MS); // Delay 200ms
  }
}

void sendUIDTask(void *param)
{
  String uidString = *(String *)param;
  bool checkNTP = timeClient.update();
  Serial.println(checkNTP);
  // Lấy thời gian
  time_t rawTime = timeClient.getEpochTime();
  struct tm *timeInfo = localtime(&rawTime);

  char dateBuffer[11];
  strftime(dateBuffer, sizeof(dateBuffer), "%Y-%m-%d", timeInfo);
  String date = String(dateBuffer);
  String time = timeClient.getFormattedTime();

  String fullTime = date + " " + time;
  Serial.println("Timestamp: " + fullTime);

  String message = "{\"uid\":\"" + uidString + "\",\"timestamp\":\"" + fullTime + "\"}";
  Serial.println("Sending: " + message);

  WiFiClient client;
  if (client.connect(serverIP, serverPort))
  {
    client.println(message);
    client.stop();
  }
  else
  {
    Serial.println("Kết nối server thất bại");
  }

  vTaskDelete(NULL); // task tự huỷ
}
