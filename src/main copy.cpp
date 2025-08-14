// #include <Wire.h>
// #include <Adafruit_GFX.h>
// #include <Adafruit_SSD1306.h>
// #include "all_frames.h"
// #include <Adafruit_PN532.h>

// #define SDA_PIN 19
// #define SCL_PIN 18
// #define BUZZER_PIN 2
// #define GPIO_PIN 4

// //=== Cấu hình màn hình OLED SSD1306 128x64 ===
// #define SCREEN_WIDTH 128
// #define SCREEN_HEIGHT 64
// #define OLED_RESET -1
// #define SCREEN_ADDRESS 0x3C

// Adafruit_PN532 nfc(SDA_PIN, SCL_PIN);
// Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// //=== Các hằng số animation chính ===
// #define TOTAL_FRAMES 744
// #define FRAME_WIDTH 128
// #define FRAME_HEIGHT 64

// // Khoảng “normal” chạy từ frame 5 → 65
// #define NORMAL_START_FRAME 5
// #define NORMAL_END_FRAME 65

// // Khoảng blink chạy từ frame 540 → 570
// #define BLINK_START_FRAME 540
// #define BLINK_END_FRAME 570

// // Khoảng “card” animation: 25 → 34, nhưng khi giữ thẻ chỉ hiển thị frame 29
// #define CARD_START_FRAME 25
// #define CARD_END_FRAME 29
// #define CARD_HOLD_FRAME 29
// #define CARD2_START_FRAME 500
// #define CARD2_END_FRAME 540

// // Thời gian random giữa hai lần blink (ms)
// #define BLINK_TIMEOUT_MIN 1240 // 10s
// #define BLINK_TIMEOUT_MAX 1240 // 60s

// // FRAME_DELAY = 16ms để ~60 FPS
// #define FRAME_DELAY 1

// //=== Biến trạng thái chung ===
// int currentFrame = NORMAL_START_FRAME;
// unsigned long lastFrameTime = 0;
// unsigned long currentTime = 0;

// //=== Blink state ===
// bool isBlinking = false;     // Đang ở trạng thái blink?
// bool blinkTriggered = false; // Đã random blink lần này chưa?
// unsigned long blinkStartTime = 0;
// unsigned long blinkDuration = 0;

// //=== Card (NFC) state ===
// bool cardDetected = false; // Có thẻ trong vùng chưa?
// bool inCardAnim = false;   // Đang chạy animation 25→34?
// int cardFrame = CARD_START_FRAME;
// bool buzzer_triggered = false;
// bool holdingCard = false;
// bool cardExited = false;

// //=== Hàm lấy thời gian random cho blink (10s → 60s) ===
// unsigned long randomBlinkTimeout()
// {
//   return random(BLINK_TIMEOUT_MIN, BLINK_TIMEOUT_MAX + 1);
// }

// // Mode chương trình
// enum Mode
// {
//   MODE_ATTENDANCE,
//   MODE_GET_ID
// };

// Mode currentMode = MODE_ATTENDANCE;

// //=== NFC setup (giả sử bạn dùng PN532 I2C; nếu SPI thì tương tự) ===
// // Ví dụ khởi PN532_I2C (bạn đã include thư viện PN532):
// //  PN532_I2C nfc_I2C(Wire);
// //  PN532 nfc(nfc_I2C);
// // Mình giả định bạn đã khởi xong `nfc` ở ngoài.
// // extern PN532 nfc;  // nếu bạn dùng I2C hoặc SPI, đảm bảo đã khởi trong sketch ngoài.

// void setup()
// {
//   Serial.begin(115200);
//   Wire.begin(SDA_PIN, SCL_PIN);

//   // Khởi OLED
//   if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
//   {
//     Serial.println(F("SSD1306 allocation failed"));
//     for (;;)
//       ;
//   }
//   display.clearDisplay();
//   display.display();

//   // Khởi NFC (nếu dùng PN532_I2C)
//   nfc.begin();
//   uint32_t versiondata = nfc.getFirmwareVersion();
//   if (!versiondata)
//   {
//     Serial.println("Khong tim thay PN532");
//     display.clearDisplay();
//     display.setCursor(0, 0);
//     display.println("Loi PN532");
//     display.display();
//     while (1)
//       ;
//   }
//   nfc.SAMConfig();

//   pinMode(BUZZER_PIN, OUTPUT);
//   pinMode(GPIO_PIN, INPUT_PULLUP);

//   // Seed random bằng analogRead để mỗi lần reset ra random khác nhau
//   randomSeed(analogRead(34));
// }

// //=== Hàm đọc NFC non-blocking, timeout 200ms ===

// void loop()
// {
//   currentTime = millis();

//   //=== 0. Đọc NFC trước, nếu có thẻ và chưa có state cardDetected, chuyển ngay sang card animation ===
//   uint8_t uid[7];
//   uint8_t uidLength;
//   // Gọi với timeout 200ms (không chặn vô hạn) :contentReference[oaicite:4]{index=4}
//   bool success = nfc.readPassiveTargetID(
//       PN532_MIFARE_ISO14443A,
//       uid,
//       &uidLength,
//       20);
//   Serial.println(success);
//   Serial.println(cardDetected);
//   Serial.println(cardExited);
//   if (success && !cardDetected && !cardExited)
//   {

//     // Mới phát hiện thẻ
//     cardDetected = true;
//     inCardAnim = true;
//     cardFrame = CARD_START_FRAME;
//     // Tắt ngay mọi trạng thái khác để chuyển sang card anim
//     isBlinking = false;
//     blinkTriggered = false;

//     String uidString = "";
//     for (uint8_t i = 0; i < uidLength; i++)
//     {
//       if (uid[i] < 0x10)
//         uidString += "0";
//       uidString += String(uid[i], HEX);
//     }

//     Serial.println("UID: " + uidString);

//     // display.clearDisplay();
//     // display.setCursor(0, 0);
//     // display.println("The quet OK");
//     // display.setCursor(0, 20);
//     // display.print("UID: ");
//     // display.println(uidString);
//     // display.display();

//     Serial.println(">>> NFC: CARD DETECTED → Bắt đầu card animation");
//     // Khi inCardAnim = true, code bên dưới sẽ return; để không thực thi animation chính.
//   }
//   else if (!success && cardDetected)
//   {
//     // Thẻ vừa rời khỏi vùng
//     holdingCard = false;
//     cardDetected = false;
//     cardFrame = CARD2_START_FRAME;
//     buzzer_triggered = false;
//     inCardAnim = false;

//     // Khởi về animation chính ngay (frame 5):
//     lastFrameTime = currentTime;
//     cardExited = true;
//     Serial.println("<<< NFC: CARD REMOVED → Quay trở lại frame 5");
//   }

//   //=== 1. Nếu đang chạy "card animation" (inCardAnim == true) ===
//   if (inCardAnim)
//   {
//     // Mỗi FRAME_DELAY ms bước qua cardFrame 25→34
//     if (currentTime - lastFrameTime >= FRAME_DELAY)
//     {
//       lastFrameTime = currentTime;
//       // Nếu trong lúc Phase1 thẻ đã rời, dừng ngay Phase1:
//       if (!cardDetected)
//       {
//         inCardAnim = false;
//         currentFrame = NORMAL_START_FRAME; // =5
//         Serial.println("→ Thẻ rời giữa Phase1, dừng Phase1, về frame 5");
//         return; // QUIT Phase1 ngay, không vẽ tiếp cardFrame
//       }
//       display.clearDisplay();

//       display.drawBitmap(0, 0, frames[cardFrame], FRAME_WIDTH, FRAME_HEIGHT, SSD1306_WHITE);
//       display.display();

//       Serial.print("CARD Frame: ");
//       Serial.print(cardFrame);
//       Serial.print("  | Time: ");
//       Serial.print(currentTime);
//       Serial.print("  | cardDetected: ");
//       Serial.print(cardDetected);
//       Serial.print("  | success: ");
//       Serial.println(success);

//       cardFrame++;
//       if (cardFrame > CARD_END_FRAME)
//       {
//         // Khi đã vượt qua frame 34, giữ luôn frame 29 nếu thẻ vẫn còn ở vùng
//         // (cardDetected vẫn true). Nếu đã rời vùng (cardDetected == false), tắt inCardAnim.
//         inCardAnim = false;
//         if (cardDetected)
//         {
//           delay(100);
//           if (!buzzer_triggered)
//           {
//             digitalWrite(BUZZER_PIN, HIGH); // Bật còi
//             delay(300);                     // Giữ còi kêu 150ms
//             digitalWrite(BUZZER_PIN, LOW);  // Tắt còi
//             delay(100);
//             digitalWrite(BUZZER_PIN, HIGH); // Bật còi
//             delay(100);                     // Giữ còi kêu 150ms
//             digitalWrite(BUZZER_PIN, LOW);  // Tắt còi
//             buzzer_triggered = true;
//           }
//           // cardFrame = CARD_HOLD_FRAME;  // giữ ở frame 29
//           holdingCard = true;
//           cardFrame = CARD2_START_FRAME; // = 470
//         }
//         else
//         {
//           // Thẻ đã rời trước khi animation hết: chuyển ngay về frame 5, tắt card anim.

//           holdingCard = false;
//           // currentFrame = NORMAL_START_FRAME;

//           Serial.println("Card anim kết thúc sớm, về frame 5");
//         }
//       }
//     }
//     // Khi inCardAnim = true, return để bỏ qua animation chính
//     return;
//   }
//   //=========================================
//   if (holdingCard)
//   {
//     if (currentTime - lastFrameTime >= FRAME_DELAY)
//     {
//       lastFrameTime = currentTime;

//       if (!cardDetected)
//       {
//         holdingCard = false;
//         currentFrame = NORMAL_START_FRAME; // =5
//         Serial.println("→ Phase2 dừng sớm (thẻ rời), về frame 5");
//         return;
//       }

//       display.clearDisplay();
//       display.drawBitmap(0, 0, frames[cardFrame], FRAME_WIDTH, FRAME_HEIGHT, SSD1306_WHITE);
//       display.display();
//       Serial.print("Holding frame: ");
//       Serial.print(cardFrame);
//       Serial.print("  | Time: ");
//       Serial.print(currentTime);
//       Serial.print("  | cardDetected: ");
//       Serial.print(cardDetected);
//       Serial.print("  | success: ");
//       Serial.println(success);
//       cardFrame++;
//       if (cardFrame > CARD2_END_FRAME)
//       {
//         cardFrame = CARD2_START_FRAME; // = 470 (loop)
//         Serial.println("quá 500, đưa về 470");
//       }
//     }
//     return; // Dừng ở Phase2
//   }

//   //=== 2. Nếu cardDetected == true nhưng inCardAnim vừa kết thúc (đang giữ frame 29) ===
//   //    (nghĩa là đã hiển thị đủ 25→34 nhưng tiếp tục giữ frame 29):
//   if (cardDetected && !inCardAnim)
//   {
//     // Giữ khung 29 cho đến khi thẻ rời vùng.
//     // Vẽ frame 29 mỗi FRAME_DELAY ms để duy trì màn hình không flicker.
//     if (currentTime - lastFrameTime >= FRAME_DELAY)
//     {
//       lastFrameTime = currentTime;
//       display.clearDisplay();
//       display.drawBitmap(0, 0, frames[CARD_HOLD_FRAME], FRAME_WIDTH, FRAME_HEIGHT, SSD1306_WHITE);
//       display.display();
//       // Không tăng currentFrame ở đây, chỉ giữ yên khung 29.
//     }
//     // Tiếp tục return để không chạy animation chính
//     return;
//   }

//   //=== 3. Nếu không cardDetected (thẻ rời), và inCardAnim đã false, quay về animation chính từ frame 5 ===
//   //    (Trường hợp thẻ rời khi đang giữ frame 29 đã handled ở trên return, bây giờ sẽ quay về frame5.)
//   if (cardExited)
//   {
//     if (currentTime - lastFrameTime >= FRAME_DELAY)
//     {
//       lastFrameTime = currentTime;
//       display.clearDisplay();

//       display.drawBitmap(0, 0, frames[cardFrame], FRAME_WIDTH, FRAME_HEIGHT, SSD1306_WHITE);
//       display.display();

//       Serial.print("CARD Frame: ");
//       Serial.print(cardFrame);
//       Serial.print("  | Time: ");
//       Serial.print(currentTime);
//       Serial.print("  | cardDetected: ");
//       Serial.print(cardDetected);
//       Serial.print("  | success: ");
//       Serial.println(success);

//       cardFrame++;

//       // if ( currentFrame > CARD2_END_FRAME) {
//       // Serial.print("adawdawdadawda");
//       // cardExited = false;
//       // currentFrame = NORMAL_START_FRAME;
//     }
//     if (cardFrame > CARD2_END_FRAME)
//     {
//       Serial.print("adawdawdadawda");
//       cardExited = false;
//       currentFrame = NORMAL_START_FRAME;
//     }
//   }

//   //=== 4. Animation chính (không trong card anim) ===

//   // 4.1 Bật BLINK khi chạm frame 65 (chỉ 1 lần mỗi chu kỳ):
//   if (!isBlinking && !blinkTriggered && currentFrame == NORMAL_END_FRAME)
//   {
//     blinkTriggered = true;
//     bool doBlink = (random(0, 2) == 1); // 50% chance nháy mắt; thay logic nếu muốn tỉ lệ khác
//     if (doBlink)
//     {
//       isBlinking = true;
//       blinkStartTime = currentTime;
//       blinkDuration = randomBlinkTimeout();
//       currentFrame = BLINK_START_FRAME;
//       Serial.print("→ Trigger BLINK tại 65 → nhảy 540 (duration = ");
//       Serial.print(blinkDuration);
//       Serial.println(" ms)");
//     }
//     else
//     {
//       // Không blink, quay về frame 5
//       currentFrame = NORMAL_START_FRAME;
//       blinkTriggered = false; // reset cho lần sau chạm 65 tiếp theo
//       Serial.println("→ Không blink, quay về frame 5");
//     }
//   }

//   // 4.2 Nếu đang BLINK, hết thời gian → tắt blink, set về frame 5 và reset blinkTriggered
//   if (isBlinking)
//   {
//     if (currentTime - blinkStartTime >= blinkDuration)
//     {
//       isBlinking = false;
//       currentFrame = NORMAL_START_FRAME; // Blink xong → về frame 5
//       blinkTriggered = false;            // <<< thêm dòng này để reset
//       Serial.println("→ Kết thúc BLINK, về frame 5 và reset blinkTriggered");
//     }
//   }

//   // 4.3 Cập nhật frame chính sau mỗi FRAME_DELAY:
//   if (currentTime - lastFrameTime >= FRAME_DELAY)
//   {
//     lastFrameTime = currentTime;
//     display.clearDisplay();

//     if (isBlinking)
//     {
//       // Đang blink: chạy 540 → 570, lặp trong khoảng đó
//       currentFrame++;
//       if (currentFrame > BLINK_END_FRAME)
//       {
//         currentFrame = BLINK_START_FRAME;
//       }
//     }
//     else
//     {
//       // Đang ở NORMAL
//       if (currentFrame < NORMAL_END_FRAME)
//       {
//         // Tăng tuần tự 5→65
//         currentFrame++;
//       }
//       else if (currentFrame == NORMAL_END_FRAME)
//       {
//         // Đến 65, nếu chưa trigger blink ở trên (4.1), giữ ở 65 cho đến khi trigger.
//         currentFrame = NORMAL_END_FRAME;
//       }
//       else
//       {
//         // Thường sẽ không rơi vào nhánh này, bởi vì khi chạm 65, ta set flag hoặc nhảy về 5.
//         // Nhưng để an toàn: nếu currentFrame >65 và không blinking, reset về 5.
//         currentFrame = NORMAL_START_FRAME;
//       }
//     }

//     // Vẽ frame chính lên OLED
//     display.drawBitmap(0, 0, frames[currentFrame], FRAME_WIDTH, FRAME_HEIGHT, SSD1306_WHITE);
//     display.display();

//     // In debug lên Serial
//     Serial.print("Main Frame: ");
//     Serial.print(currentFrame);
//     Serial.print("  | isBlinking: ");
//     Serial.print(isBlinking);
//     Serial.print("  | blinkTriggered: ");
//     Serial.print(blinkTriggered);
//     Serial.print("  | cardDetected: ");
//     Serial.print(cardDetected);
//     Serial.print("  | success: ");
//     Serial.print(success);
//     Serial.print("  | Time: ");
//     Serial.println(currentTime);
//   }
// }
