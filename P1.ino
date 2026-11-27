/*
 * RF 433MHz (ASK) - MẠCH PHÁT
 * Board : Arduino Uno / Nano
 * Module: FS1000A (hoặc tương đương) - chân DATA nối D12
 * Thư viện: RadioHead (cài qua Library Manager)
 *
 * Mỗi 1 giây phát chuỗi cố định "Xin chao".
 * Chuỗi này phải giống hệt EXPECTED ở mạch thu thì bên thu mới báo DUNG.
 */

#include <RH_ASK.h>
#include <SPI.h>   // RadioHead cần include dù không dùng SPI

// RH_ASK(tốc độ bps, chân RX, chân TX, chân PTT)
// Mạch phát chỉ dùng chân TX = 12
RH_ASK driver(2000, 11, 12, 10);

const char *MSG = "vua 38";   // chuỗi cần phát (không dấu)

void setup() {
  Serial.begin(9600);
  if (!driver.init()) {
    Serial.println(F("Loi: khong khoi tao duoc RF driver"));
    while (true) {}
  }
  Serial.println(F("=== RF 433MHz ASK - MACH PHAT ==="));
}

void loop() {
  driver.send((uint8_t *)MSG, strlen(MSG));
  driver.waitPacketSent();            // chờ phát xong

  Serial.print(F("Da phat: "));
  Serial.println(MSG);

  delay(1000);
}
