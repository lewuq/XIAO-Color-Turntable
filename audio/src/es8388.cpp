#include "es8388.h"

#include <Wire.h>

#include "board_pins.h"

namespace {

constexpr uint8_t kAddress = 0x10;  // CE tied low, 7-bit I2C address.
constexpr uint8_t kChipPower = 0x02;
constexpr uint8_t kDacPower = 0x04;
constexpr uint8_t kDacMute = 0x19;
constexpr uint8_t kRightMixer = 0x2A;
constexpr uint8_t kRout1Volume = 0x2F;
constexpr uint8_t kRout2Volume = 0x31;
constexpr uint8_t kOut1Enabled = 0x30;  // LOUT1 and ROUT1 to CN1.
constexpr uint8_t kOut2Enabled = 0x0C;  // LOUT2 and ROUT2 to LPA2010S.
constexpr uint8_t kUnmuted = 0x22;
constexpr uint8_t kMuted = kUnmuted | 0x04;

uint8_t outputPower(OutputRoute route) {
  return route == OutputRoute::Headphones ? kOut1Enabled : kOut2Enabled;
}

}  // namespace

bool Es8388::prepare() {
  if (ready_) {
    return true;
  }
  if (!busStarted_) {
    busStarted_ = Wire.begin(board::kCodecSda, board::kCodecScl, 100000);
    if (!busStarted_) {
      Serial.println("ES8388: could not start I2C.");
      return false;
    }
  }

  // Apply the ES8388 playback startup settings while the amplifier is shut down.
  // Set codec slave mode before enabling the ESP32's BCLK and LRCK outputs.
  constexpr uint8_t registers[][2] = {
      {0x08, 0x00},               // Clock slave.
      {kDacMute, kMuted},         // DAC muted during startup.
      {kDacPower, 0xC0},          // Disable DACs and analog output drivers.
      {0x03, 0xFF},               // ADC, mic bias and input stages off.
      {0x01, 0x50},               // Enable analog power and bias.
      {kChipPower, 0xF0},         // Hold the state machines in reset with references on.
      {0x00, 0x36},               // Shared sample rate, DAC MCLK, reference and VMID on.
      {0x2B, 0x80},               // Share the serial LRCK and use the external MCLK.
      {0x17, 0x20},               // 32-bit Philips I2S input.
      {0x18, 0x02},               // Single speed, 256 MCLK cycles per LRCK period.
      {0x1A, 0x00}, {0x1B, 0x00}, // DAC gain 0 dB. The player scales PCM volume.
      {0x26, 0x00},               // Select the default mixer inputs.
      {0x27, 0x90}, {kRightMixer, 0x90},  // Route each DAC to its output mixer.
      {0x2D, 0x10},               // Use the 40 kOhm VREF path so R8 can pull detection low with OUT1 off.
      {0x2E, 0x1E}, {kRout1Volume, 0x1E}, // LOUT1/ROUT1 (CN1 headphone output), 0 dB.
      {0x30, 0x1E}, {kRout2Volume, 0x1E}, // LOUT2/ROUT2 (speaker amplifier input), 0 dB.
  };
  for (const auto &reg : registers) {
    if (!write(reg[0], reg[1])) {
      return false;
    }
  }
  return true;
}

bool Es8388::start(OutputRoute route) {
  if (ready_) {
    return true;
  }
  // Start the DAC state machine once MCLK is running, leaving the ADC off.
  if (!write(kDacPower, 0x00) || !write(kChipPower, 0xAA)) {
    return false;
  }
  delay(500);  // Playback startup settling time in the ES8388 user guide.
  ready_ = selectOutput(route);
  if (ready_) {
    Serial.println("ES8388 ready at I2C address 0x10.");
  }
  return ready_;
}

bool Es8388::selectOutput(OutputRoute route) {
  return write(kDacPower, outputPower(route));
}

void Es8388::reportPlaybackRegisters(OutputRoute route) {
  const int power = read(kDacPower);
  const int mute = read(kDacMute);
  const uint8_t expectedPower = outputPower(route);
  if (power < 0 || mute < 0) {
    Serial.println("ES8388 output register readback failed.");
    return;
  }
  Serial.printf("ES8388 readback: DACPOWER=0x%02X (expected 0x%02X) "
                "DACCONTROL3=0x%02X (expected 0x%02X)\n",
                static_cast<unsigned>(power), static_cast<unsigned>(expectedPower),
                static_cast<unsigned>(mute), static_cast<unsigned>(kUnmuted));
  const int rightMixer = read(kRightMixer);
  const bool headphones = route != OutputRoute::Speaker;
  const int rightVolume = read(headphones ? kRout1Volume : kRout2Volume);
  if (rightMixer < 0 || rightVolume < 0) {
    Serial.println("ES8388 right path register readback failed.");
    return;
  }
  Serial.printf("ES8388 right path: mixer=0x%02X (expected 0x90) %s=0x%02X (expected 0x1E)\n",
                static_cast<unsigned>(rightMixer), headphones ? "ROUT1VOL" : "ROUT2VOL",
                static_cast<unsigned>(rightVolume));
}

int Es8388::read(uint8_t reg) {
  Wire.beginTransmission(kAddress);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(kAddress, 1) != 1) {
    return -1;
  }
  return Wire.read();
}

bool Es8388::write(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(kAddress);
  Wire.write(reg);
  Wire.write(value);
  const uint8_t status = Wire.endTransmission();
  if (status != 0) {
    ready_ = false;
    Serial.printf("ES8388 I2C write failed at reg 0x%02X (status %u)\n",
                  static_cast<unsigned>(reg), static_cast<unsigned>(status));
    return false;
  }
  return true;
}

bool Es8388::setMuted(bool muted) {
  return write(kDacMute, muted ? kMuted : kUnmuted);
}
