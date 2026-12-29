#pragma once

#include <cstdint>

enum class OutputRoute { Speaker, Headphones };

// I2C control for the board's playback codec. The ESP32 supplies the I2S clocks.
class Es8388 {
 public:
  bool prepare();  // Set slave mode before starting the ESP32 I2S clocks.
  bool start(OutputRoute route);  // Start the DAC once its MCLK is available.
  bool ready() const { return ready_; }
  bool setMuted(bool muted);
  bool selectOutput(OutputRoute route);
  void reportPlaybackRegisters(OutputRoute route);

 private:
  int read(uint8_t reg);
  bool write(uint8_t reg, uint8_t value);

  bool busStarted_ = false;
  bool ready_ = false;
};
