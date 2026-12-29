#pragma once

#include <Arduino.h>

namespace board {

// XIAO_AUDIO_PLAYER_V10_SCH_20261118. D labels come from the XIAO ESP32-S3 Plus variant.
inline constexpr uint8_t kSdCs = D0;
inline constexpr uint8_t kSdSck = D8;
inline constexpr uint8_t kSdMiso = D9;
inline constexpr uint8_t kSdMosi = D10;

inline constexpr uint8_t kI2sBclk = D1;
inline constexpr uint8_t kI2sMclk = D2;
inline constexpr uint8_t kI2sLrck = D3;
inline constexpr uint8_t kCodecSda = D4;
inline constexpr uint8_t kCodecScl = D5;
inline constexpr uint8_t kI2sDataOut = D6;  // ESP32 TX to ES8388 DSDIN.
inline constexpr uint8_t kI2sDataIn = D7;   // ES8388 ASDOUT, reserved for recording.

inline constexpr uint8_t kUser1 = D11;
inline constexpr uint8_t kUser2 = D12;
inline constexpr uint8_t kUser3 = D13;
inline constexpr uint8_t kBootPin = 0;  // The XIAO BOOT button pulls GPIO0 low.
inline constexpr uint8_t kEarjackDetect = D14;
inline constexpr uint8_t kSpeakerEnable = D15;  // High releases LPA2010S shutdown.

}  // namespace board
