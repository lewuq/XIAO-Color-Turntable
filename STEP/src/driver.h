#pragma once
#include <Arduino.h>
#include <Wire.h>

namespace drv {
// 0.180 V / (0.120 + 0.020 ohm) * (9+1)/32 / sqrt(2).
constexpr int current = 284; // nominal RMS mA per phase
inline void enable(bool on) { digitalWrite(D11, on ? LOW : HIGH); }
inline void begin() {
  pinMode(D11, OUTPUT);
  enable(false);
  for (uint8_t p : {D2, D3, D12, D14}) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
  pinMode(D13, INPUT);
  Serial1.begin(115200, SERIAL_8N1, D1, D0);
  Wire.begin(D4, D5, 400000);
  Wire.setTimeOut(10);
}
inline void pulse(bool forward) {
  digitalWrite(D3, forward);
  delayMicroseconds(1);
  digitalWrite(D2, HIGH);
  delayMicroseconds(2);
  digitalWrite(D2, LOW);
  delayMicroseconds(1);
}
inline volatile int field=-1,rawCode=-1;
inline bool readAngle(float &degrees) {
  Wire.beginTransmission(0x36);
  Wire.write(uint8_t(0x0b)); // STATUS, RAW_ANGLE high and low
  if (Wire.endTransmission(false) ||
      Wire.requestFrom(uint8_t(0x36), size_t(3), true) != 3) {field=-1;return false;}
  int status = Wire.read();
  int hi = Wire.read();
  int lo = Wire.read();
  field=status;rawCode=((hi&15)<<8)|lo;
  if ((status & 0x38) != 0x20 || hi < 0 || lo < 0) return false;
  degrees = (((hi & 15) << 8) | lo) * (360.0f / 4096);
  return true;
}
inline uint8_t crc(const uint8_t *data, int n) {
  uint8_t value = 0;
  while (n--) {
    uint8_t b = *data++;
    for (int i = 0; i < 8; ++i, b >>= 1)
      value = (value << 1) ^ ((((value >> 7) ^ b) & 1) ? 7 : 0);
  }
  return value;
}
inline bool readReg(uint8_t reg, uint32_t &value) {
  uint8_t q[] = {5, 0, reg, 0};
  q[3] = crc(q, 3);
  while (Serial1.available()) Serial1.read();
  Serial1.write(q, sizeof q);
  uint8_t r[8] = {};
  uint32_t start = millis();
  while (millis() - start < 25) {
    int b = Serial1.read();
    if (b < 0) { delay(1); continue; }
    // Sliding window discards the local echo on the shared PDN_UART line.
    memmove(r, r + 1, 7);
    r[7] = uint8_t(b);
    if ((r[0] & 15) == 5 && r[1] == 255 && r[2] == reg && crc(r, 7) == r[7]) {
      value = (uint32_t(r[3]) << 24) | (uint32_t(r[4]) << 16) |
              (uint32_t(r[5]) << 8) | r[6];
      return true;
    }
  }
  return false;
}
inline void writeReg(uint8_t reg, uint32_t value) {
  uint8_t q[] = {5, 0, uint8_t(reg | 128), uint8_t(value >> 24),
                 uint8_t(value >> 16), uint8_t(value >> 8), uint8_t(value), 0};
  q[7] = crc(q, 7);
  Serial1.write(q, sizeof q);
  Serial1.flush();
  delay(2);
}
inline bool configure() {
  enable(false);
  uint32_t before, after, chop, v;
  if (!readReg(6, v) || (v >> 24) != 0x21 || !readReg(2, before) ||
      !readReg(0x6c, chop)) return false;
  // Use internal voltage reference, external shunts, register microstep selection.
  constexpr uint32_t gconf = (1u << 6) | (1u << 7) | (1u << 8);
  chop = (chop & ~0x2f00000fu) | (4u << 24) | (1u << 17) | 3u;
  writeReg(0x10, (6u << 16) | (9u << 8) | 4u); // IHOLD_IRUN
  writeReg(0x6c, chop); // MRES=4, VSENSE=1, DEDGE=0
  writeReg(0, gconf);
  return readReg(2, after) && uint8_t(after - before) == 3 &&
         readReg(0, v) && v == gconf && readReg(0x6c, v) && v == chop &&
         readReg(0x6f, v) && !(v & 0x3fu);
}
} // namespace drv
