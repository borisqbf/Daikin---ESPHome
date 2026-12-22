#pragma once
#include <array>
#include <cstdint>

// ARC466A26, three checksummed sections, LSB first.
namespace esphome::daikin280 {
using Frame = std::array<uint8_t, 35>;
enum Mode : uint8_t { AUTO = 0, DRY = 2, COOL = 3, HEAT = 4, FAN = 6 };

inline uint8_t checksum(const Frame &f, int start, int end) {
  uint8_t sum = 0;
  for (int i = start; i < end; ++i) sum += f[i];
  return sum;
}

inline Frame encode(bool power, uint8_t mode, uint8_t half_degrees, uint8_t fan,
                    bool vertical, bool horizontal, bool boost, bool eco) {
  Frame f{0x11,0xda,0x27,0,0xc5,0x10,0,0,
          0x11,0xda,0x27,0,0x42,0,0x10,0,
          0x11,0xda,0x27,0,0,0,0,0,0,0,0,6,0x60,0,0,0xc5,0,8,0};
  f[21] = (mode << 4) | 8 | power;
  f[22] = mode == FAN ? 50 : mode == DRY ? 0xc0 : half_degrees;
  f[24] = (fan << 4) | (vertical ? 15 : 0);
  f[25] = horizontal ? 15 : 0;
  f[29] = boost;
  f[32] = eco && !boost ? 4 : 0;
  f[7] = checksum(f, 0, 7);
  f[15] = checksum(f, 8, 15);
  f[34] = checksum(f, 16, 34);
  return f;
}

template<class Output> void send_frame(Output &out, const Frame &f) {
  for (int i = 0; i < 5; ++i) out.item(430, 435);
  out.item(430, 25100);
  for (int i = 0; i < 35; ++i) {
    if (i == 0 || i == 8 || i == 16) out.item(3500, 1700);
    for (int bit = 0; bit < 8; ++bit)
      out.item(430, (f[i] & (1 << bit)) ? 1305 : 435);
    if (i == 7 || i == 15) out.item(430, 35500);
  }
  out.item(430, 0);
}

template<class Input> bool receive_frame(const Input &in, Frame &f) {
  if (in.size() != 583 && in.size() != 584) return false;
  int p = 0;
  auto mark = [](int m) { return m >= 230 && m <= 650; };
  // Classify by total period to tolerate receiver pulse stretching.
  auto read_bit = [&]() -> int {
    int m = in[p++], s = in[p++];
    if (!mark(m) || s > -150 || s < -1650) return -1;
    if (m-s >= 650 && m-s <= 1120) return 0;
    if (m-s >= 1400 && m-s <= 2100) return 1;
    return -1;
  };
  for (int i = 0; i < 5; ++i) if (read_bit() != 0) return false;
  if (!mark(in[p++]) || in[p] > -20000 || in[p] < -33000) return false;
  ++p;
  for (int i = 0; i < 35; ++i) {
    if (i == 0 || i == 8 || i == 16) {
      if (in[p] < 2800 || in[p] > 4200 || in[p+1] > -1200 || in[p+1] < -2200) return false;
      p += 2;
    }
    f[i] = 0;
    for (int j = 0; j < 8; ++j) {
      int b = read_bit();
      if (b < 0) return false;
      f[i] |= b << j;
    }
    if (i == 7 || i == 15) {
      if (!mark(in[p++]) || in[p] > -25000 || in[p] < -42000) return false;
      ++p;
    }
  }
  if (!mark(in[p])) return false;
  for (int start : {0,8,16}) {
    int end = start == 16 ? 34 : start + 7;
    if (f[start] != 0x11 || f[start+1] != 0xda || f[start+2] != 0x27 ||
        checksum(f,start,end) != f[end]) return false;
  }
  int mode = f[21] >> 4, fan = f[24] >> 4;
  return (mode == FAN || mode == DRY ||
          ((mode == COOL || mode == HEAT || mode == AUTO) && f[22] >= 20 && f[22] <= 64)) &&
         ((fan >= 3 && fan <= 7) || fan == 10 || fan == 11);
}
}  // namespace esphome::daikin280
