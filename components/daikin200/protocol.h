#pragma once
#include <array>
#include <cstdint>

// Daikin BRC4M150W16, IRremoteESP8266 issues #1802 and #2299.
namespace esphome::daikin200 {
using Frame = std::array<uint8_t, 25>;
enum Mode : uint8_t { FAN = 0, HEAT = 1, COOL = 2, AUTO = 3, DRY = 7 };

inline uint8_t checksum(const Frame &f, int start, int end) {
  uint8_t sum = 0;
  for (int i = start; i < end; ++i) sum += f[i];
  return sum;
}

inline uint8_t command(uint8_t mode) {
  return mode == FAN ? 0x63 : mode == DRY ? 0x23 : 0x73;
}

inline Frame encode(bool power, uint8_t mode, uint8_t degrees, uint8_t fan, uint8_t vane) {
  Frame f{0x11, 0xDA, 0x17, 0x48, 0x04, 0, 0,
          0x11, 0xDA, 0x17, 0x48, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x20};
  f[12] = command(mode);
  f[14] = (mode << 4) | power;
  if (mode != FAN && mode != DRY) f[17] = (degrees - 9) * 2;
  f[18] = ((mode == DRY ? 0 : fan) << 4) | vane;
  f[6] = checksum(f, 0, 6);
  f[24] = checksum(f, 7, 24);
  return f;
}

template<class Output> void send_frame(Output &out, const Frame &f) {
  for (int i = 0; i < 25; ++i) {
    if (i == 0 || i == 7) out.item(4920, 2230);
    for (int bit = 0; bit < 8; ++bit)
      out.item(290, (f[i] & (1 << bit)) ? 1850 : 780);
    if (i == 6) out.item(290, 29400);
  }
  out.item(290, 0);
}

// A demodulator may lengthen each mark and shorten its space. The sum
// stays near 1070 or 2140 us even on the D1 Mini with ~405 us marks.
template<class Input> bool receive_frame(const Input &in, Frame &f) {
  if (in.size() < 407 || in.size() > 408) return false;
  int p = 0;
  for (int i = 0; i < 25; ++i) {
    if (i == 0 || i == 7) {
      if (in[p] < 4000 || in[p] > 5900 || in[p+1] > -1600 || in[p+1] < -2900) return false;
      p += 2;
    }
    f[i] = 0;
    for (int bit = 0; bit < 8; ++bit) {
      int32_t mark = in[p++], space = in[p++];
      if (mark < 150 || mark > 550 || space > -400 || space < -2400) return false;
      int32_t period = mark - space;
      if (period >= 1700 && period <= 2600) f[i] |= 1 << bit;
      else if (period < 800 || period > 1400) return false;
    }
    if (i == 6 || i == 24) {
      if (in[p] < 150 || in[p] > 550) return false;
      ++p;
      if (i == 6) {
        if (in[p] > -24000 || in[p] < -35000) return false;
        ++p;
      }
    }
  }
  for (int i : {0, 7})
    if (f[i] != 0x11 || f[i+1] != 0xDA || f[i+2] != 0x17 || f[i+3] != 0x48) return false;
  const uint8_t mode = f[14] >> 4, vane = f[18] & 15;
  return f[6] == checksum(f, 0, 6) && f[24] == checksum(f, 7, 24) &&
         (mode <= AUTO || mode == DRY) && f[12] == command(mode) &&
         (f[18] >> 4) <= 5 && (vane <= 4 || vane == 7 || vane == 15) &&
         (mode == FAN || mode == DRY || (f[17] >= 2 && f[17] <= 46));
}
}  // namespace esphome::daikin200
