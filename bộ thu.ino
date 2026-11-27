

#include <RH_ASK.h>
#include <SPI.h>   // RadioHead cần include dù không dùng SPI
#include <Wire.h>
#include <U8g2lib.h>

// ====== CẤU HÌNH ======
const char *EXPECTED = "vua 38";   // chuỗi gốc để so sánh
const unsigned long TIMEOUT_MS = 3000;  // quá 3s không nhận gói nào -> báo mất tín hiệu

// Chọn loại chip OLED: 1 = SH1106 (phổ biến với màn 1.3"), 0 = SSD1306
#define OLED_IS_SH1106 1
// ======================

// Mạch thu chỉ dùng chân RX = 11
RH_ASK driver(2000, 11, 12, 10);

// Chế độ page buffer (_1_) tiết kiệm RAM cho Uno
#if OLED_IS_SH1106
U8G2_SH1106_128X64_NONAME_1_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#else
U8G2_SSD1306_128X64_NONAME_1_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
#endif

char lastMsg[RH_ASK_MAX_MESSAGE_LEN + 1] = "";
bool hasMsg = false;
bool lastMatch = false;
bool lastOnline = false;
unsigned long lastRxTime = 0;
unsigned long lastDraw = 0;
unsigned int okCount = 0;      // số gói nhận đúng nội dung
unsigned int wrongCount = 0;   // số gói nhận được nhưng sai nội dung

// Dò địa chỉ OLED trên I2C, trả về 0 nếu không thấy
uint8_t findOled() {
  Wire.begin();
#ifdef WIRE_HAS_TIMEOUT
  Wire.setWireTimeout(3000, true);   // 3ms; tự reset bus nếu bị kẹt (SDA/SCL bị kéo thấp)
#endif
  const uint8_t candidates[2] = {0x3C, 0x3D};
  for (uint8_t i = 0; i < 2; i++) {
    Wire.beginTransmission(candidates[i]);
    if (Wire.endTransmission() == 0) return candidates[i];
  }
  return 0;
}

// Màn hình khởi động: để biết OLED có hoạt động không trước khi khởi tạo RF
void showBoot(const char *text) {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(0, 10, "RF 433MHz RX");
    oled.drawHLine(0, 13, 128);
    oled.drawStr(0, 32, text);
  } while (oled.nextPage());
}

void drawScreen(bool online) {
  char line[22];

  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(0, 9, "RF 433MHz RX");
    oled.drawStr(online ? 104 : 98, 9, online ? "[ON]" : "[MAT]");
    oled.drawHLine(0, 12, 128);

    snprintf(line, sizeof(line), "Mong doi: %s", EXPECTED);
    oled.drawStr(0, 24, line);

    snprintf(line, sizeof(line), "Da nhan : %s", hasMsg ? lastMsg : "...");
    oled.drawStr(0, 36, line);

    oled.setFont(u8g2_font_7x13B_tf);
    if (!hasMsg)        oled.drawStr(0, 50, "CHUA NHAN");
    else if (lastMatch) oled.drawStr(0, 50, "KET QUA: DUNG");
    else                oled.drawStr(0, 50, "KET QUA: SAI");

    oled.setFont(u8g2_font_6x10_tf);
    snprintf(line, sizeof(line), "OK:%u SAI:%u BAD:%u",
             okCount, wrongCount, (unsigned int)driver.rxBad());
    oled.drawStr(0, 62, line);
  } while (oled.nextPage());
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("=== RF 433MHz ASK - MACH THU ==="));

  // Bước 1: dò OLED trên I2C
  Serial.println(F("[1/3] Dang quet I2C..."));
  Serial.flush();
  uint8_t addr = findOled();
  if (addr == 0) {
    Serial.println(F("[!] Khong tim thay OLED tren I2C (0x3C/0x3D)."));
    Serial.println(F("    Kiem tra: SDA->A4, SCL(SCK)->A5, VCC, GND."));
    addr = 0x3C;  // vẫn thử địa chỉ mặc định
  } else {
    Serial.print(F("OLED tim thay o dia chi 0x"));
    Serial.println(addr, HEX);
  }

  // Bước 2: khởi tạo OLED
  Serial.println(F("[2/3] Dang khoi tao OLED..."));
  Serial.flush();
  oled.setI2CAddress(addr << 1);   // U8g2 dùng địa chỉ dạng 8 bit
  oled.begin();
  oled.setBusClock(400000);
  showBoot("Dang khoi dong...");

  // Bước 3: khởi tạo RF
  Serial.println(F("[3/3] Dang khoi tao RF..."));
  Serial.flush();
  if (!driver.init()) {
    Serial.println(F("[!] Khong khoi tao duoc RF driver"));
    showBoot("RF init THAT BAI");
    while (true) {}
  }

  Serial.print(F("Chuoi mong doi: \""));
  Serial.print(EXPECTED);
  Serial.println(F("\""));
  Serial.println(F("Dang cho du lieu..."));
  drawScreen(false);
}

void loop() {
  uint8_t buf[RH_ASK_MAX_MESSAGE_LEN];
  uint8_t buflen = sizeof(buf);

  if (driver.recv(buf, &buflen)) {
    memcpy(lastMsg, buf, buflen);
    lastMsg[buflen] = '\0';

    hasMsg = true;
    lastRxTime = millis();
    lastMatch = (strcmp(lastMsg, EXPECTED) == 0);

    if (lastMatch) okCount++;
    else wrongCount++;

    Serial.print(F("[RX] Nhan: \""));
    Serial.print(lastMsg);
    Serial.print(F("\" | Mong doi: \""));
    Serial.print(EXPECTED);
    Serial.print(F("\" => "));
    Serial.print(lastMatch ? F("DUNG") : F("SAI"));
    Serial.print(F("  (OK="));
    Serial.print(okCount);
    Serial.print(F(", SAI="));
    Serial.print(wrongCount);
    Serial.print(F(", BAD="));
    Serial.print(driver.rxBad());
    Serial.println(F(")"));

    drawScreen(true);
    lastOnline = true;
    lastDraw = millis();
  }

  // Theo dõi trạng thái mất tín hiệu và làm mới màn hình định kỳ
  bool online = hasMsg && (millis() - lastRxTime < TIMEOUT_MS);

  if (online != lastOnline) {
    if (!online && hasMsg) {
      Serial.println(F("[!] Mat tin hieu (khong nhan duoc goi nao)"));
    }
    drawScreen(online);
    lastOnline = online;
    lastDraw = millis();
  } else if (millis() - lastDraw > 1000) {
    drawScreen(online);
    lastDraw = millis();
  }
}
