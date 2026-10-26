#pragma once
#include <Arduino.h>
#include <FastLED.h>

constexpr uint16_t MAX_PL = 10;
constexpr uint16_t MAX_WS = 300;
constexpr uint8_t PROP_COUNT = 5;
enum PropMode : uint8_t { FIXED, CANDLE, FIRE, POTION, PULSE };
enum HouseMode : uint8_t { SOLID, WINDOWS, ALTERNATE, UP, DOWN, BOUNCE, RANDOM_WINDOWS, PARALLEL_WINDOWS, ALTERNATE_WINDOWS, FLOOR_HALVES };

struct PropConfig {
  uint32_t color;
  uint8_t brightness;
  uint8_t mode;
  bool enabled;
};
struct FloorConfig {
  uint32_t color;
  uint16_t count;
  bool enabled;
};
struct Config {
  uint32_t version;
  PropConfig props[PROP_COUNT];
  FloorConfig floors[3];
  uint16_t interval;
  uint8_t groupSize;
  uint8_t houseMode;
  uint8_t plBrightness;
  uint8_t wsBrightness;
  bool enabled;
  bool plEnabled;
  bool wsEnabled;
  bool cycleColors;
};

inline Config defaultConfig() {
  Config c{};
  c.version = 5;
  c.props[0] = {0x24FF18, 200, POTION, true};
  c.props[1] = {0xFF5808, 230, FIRE, true};
  c.props[2] = {0xFFD078, 200, CANDLE, true};
  c.props[3] = {0xFFD078, 200, CANDLE, true};
  c.props[4] = {0x1260FF, 200, PULSE, true};
  c.floors[0] = {0xFF740C, 13, true};
  c.floors[1] = {0x8D32FF, 13, true};
  c.floors[2] = {0x20FF65, 0, false}; // Reserved slot: no tower in this layout.
  c.interval = 850;
  c.groupSize = 3;
  c.houseMode = WINDOWS;
  c.plBrightness = 160;
  c.wsBrightness = 70;
  c.enabled = c.plEnabled = c.wsEnabled = c.cycleColors = true;
  return c;
}

inline bool validConfig(const Config &c) {
  if (c.version != 5 || c.interval < 150 || c.interval > 5000 ||
      c.groupSize < 1 || c.groupSize > 10 || c.houseMode > FLOOR_HALVES) return false;
  if (c.floors[2].count != 0 || c.floors[2].enabled) return false;
  uint32_t total = 0;
  for (const auto &p : c.props) if (p.mode > PULSE || p.color > 0xFFFFFF) return false;
  for (const auto &f : c.floors) {
    if (f.count > MAX_WS || f.color > 0xFFFFFF) return false;
    total += f.count;
  }
  return total <= MAX_WS;
}

struct WindowBlock { uint16_t start; uint8_t size; uint8_t floor; };

// Each block stays within its floor. Disabled floors keep their physical offsets.
inline uint16_t buildBlocks(const Config &c, WindowBlock *blocks) {
  uint16_t offset = 0, count = 0;
  for (uint8_t f = 0; f < 3; ++f) {
    if (c.floors[f].enabled) {
      for (uint16_t i = 0; i < c.floors[f].count; i += c.groupSize) {
        uint16_t remaining = c.floors[f].count - i;
        blocks[count++] = {static_cast<uint16_t>(offset + i),
                           static_cast<uint8_t>(remaining < c.groupSize ? remaining : c.groupSize), f};
      }
    }
    offset += c.floors[f].count;
  }
  return count;
}

// Local offsets within each 13-LED floor. Unlisted LEDs stay dark in window modes.
inline uint16_t buildWindowBlocks(const Config &c, WindowBlock *blocks) {
  static const WindowBlock windows[] = {
    {0, 3, 0}, {3, 3, 0}, {8, 3, 0}, {11, 2, 0},
    {0, 1, 1}, {2, 2, 1}, {5, 2, 1}, {7, 2, 1}
  };
  uint16_t count = 0;
  for (const auto &window : windows) {
    const auto &floor = c.floors[window.floor];
    if (!floor.enabled || window.start >= floor.count) continue;
    const uint16_t remaining = floor.count - window.start;
    const uint16_t offset = window.floor == 0 ? 0 : c.floors[0].count;
    blocks[count++] = {static_cast<uint16_t>(offset + window.start),
                       static_cast<uint8_t>(remaining < window.size ? remaining : window.size),
                       window.floor};
  }
  return count;
}

class Lighting {
 public:
  CRGB pl[MAX_PL];
  CRGB ws[MAX_WS];

  void reset(uint32_t now) {
    epoch = lastStep = now;
    step = 0;
    randomBlock = -1;
    previousRandom = -1;
    for (auto &s : flicker) s = {0, 180, 180, 0, 0};
  }

  void render(const Config &c, uint32_t now) {
    fill_solid(pl, MAX_PL, CRGB::Black);
    fill_solid(ws, MAX_WS, CRGB::Black);
    if (!c.enabled) return;
    if (c.plEnabled) renderProps(c, now);
    if (c.wsEnabled) renderHouse(c, now);
  }

 private:
  struct Flicker { uint32_t changed; uint8_t value; uint8_t target; uint8_t white; uint8_t whiteTarget; };
  Flicker flicker[PROP_COUNT]{};
  WindowBlock blocks[MAX_WS];
  uint32_t epoch = 0, lastStep = 0, step = 0;
  int16_t randomBlock = -1, previousRandom = -1;

  static uint8_t approach(uint8_t value, uint8_t target) {
    int delta = static_cast<int>(target) - value;
    return value + (delta == 0 ? 0 : (delta > 0 ? max(1, delta / 4) : min(-1, delta / 4)));
  }

  void renderProps(const Config &c, uint32_t now) {
    for (uint8_t i = 0; i < PROP_COUNT; ++i) {
      const auto &p = c.props[i];
      if (!p.enabled) continue;
      CRGB shade(p.color);
      uint8_t intensity = 255;
      auto &s = flicker[i];
      if (p.mode == CANDLE || p.mode == FIRE) {
        if (now - s.changed >= (p.mode == FIRE ? 90u : 140u) + i * 17u) {
          s.changed = now;
          s.target = p.mode == FIRE ? random8(55, 255) : random8(155, 255);
          s.whiteTarget = random8(0, 180);
        }
        s.value = approach(s.value, s.target);
        s.white = approach(s.white, s.whiteTarget);
        intensity = s.value;
        if (p.mode == CANDLE) shade = blend(shade, CRGB(255, 246, 225), s.white);
        else shade = blend(CRGB(255, 12, 0), shade, s.value);
      } else if (p.mode == POTION) {
        const uint8_t wave = sin8(static_cast<uint8_t>((now - epoch) / 19 + i * 47));
        intensity = 110 + scale8(wave, 145);
        shade = blend(shade, CRGB(150, 255, 70), scale8(wave, 35));
      } else if (p.mode == PULSE) {
        intensity = 150 + scale8(sin8(static_cast<uint8_t>((now - epoch) / 23)), 105);
      }
      shade.nscale8_video(intensity);
      shade.nscale8_video(p.brightness);
      shade.nscale8_video(c.plBrightness);
      pl[i] = shade;
    }
  }

  CRGB floorColor(const Config &c, uint8_t floor) const {
    // Rotate the two floor colors, once per three steps.
    uint8_t index = c.cycleColors ? (floor + (step / 3) % 2) % 2 : floor;
    CRGB shade(c.floors[index].color);
    shade.nscale8_video(c.wsBrightness);
    return shade;
  }

  void paintBlock(const Config &c, const WindowBlock &b) {
    fill_solid(ws + b.start, b.size, floorColor(c, b.floor));
  }

  void renderHouse(const Config &c, uint32_t now) {
    const bool windowMode = c.houseMode == WINDOWS || c.houseMode == RANDOM_WINDOWS ||
                            c.houseMode == PARALLEL_WINDOWS || c.houseMode == ALTERNATE_WINDOWS;
    const uint16_t count = windowMode ? buildWindowBlocks(c, blocks) : buildBlocks(c, blocks);
    if (!count) return;
    if (now - lastStep >= c.interval) {
      lastStep = now;
      ++step;
      randomBlock = -1;
    }
    if (c.houseMode == SOLID) {
      for (uint16_t i = 0; i < count; ++i) paintBlock(c, blocks[i]);
    } else if (c.houseMode == WINDOWS) {
      paintBlock(c, blocks[step % count]);
    } else if (c.houseMode == RANDOM_WINDOWS) {
      if (randomBlock < 0) {
        randomBlock = random16(count);
        if (count > 1 && randomBlock == previousRandom) randomBlock = (randomBlock + 1) % count;
        previousRandom = randomBlock;
      }
      paintBlock(c, blocks[randomBlock]);
    } else if (c.houseMode == FLOOR_HALVES) {
      uint8_t active[3], n = 0;
      for (uint8_t f = 0; f < 3; ++f)
        if (c.floors[f].enabled && c.floors[f].count) active[n++] = f;
      if (!n) return;
      const uint8_t floor = active[(step / 2) % n];
      uint16_t start = 0;
      for (uint8_t f = 0; f < floor; ++f) start += c.floors[f].count;
      const uint16_t length = c.floors[floor].count;
      const uint16_t firstHalf = (length + 1) / 2;
      const bool second = (step % 2) && length > 1;
      if (second) start += firstHalf;
      fill_solid(ws + start, second ? length - firstHalf : firstHalf, floorColor(c, floor));
    } else if (c.houseMode == PARALLEL_WINDOWS || c.houseMode == ALTERNATE_WINDOWS) {
      uint8_t active[3], n = 0;
      for (uint8_t f = 0; f < 3; ++f)
        if (c.floors[f].enabled && c.floors[f].count) active[n++] = f;
      for (uint8_t a = 0; a < n; ++a) {
        if (c.houseMode == ALTERNATE_WINDOWS && a != step % n) continue;
        uint16_t first = 0;
        while (first < count && blocks[first].floor != active[a]) ++first;
        uint16_t length = 0;
        while (first + length < count && blocks[first + length].floor == active[a]) ++length;
        if (length) paintBlock(c, blocks[first + (c.houseMode == ALTERNATE_WINDOWS ? step / n : step) % length]);
      }
    } else if (c.houseMode == ALTERNATE) {
      for (uint16_t i = 0; i < count; ++i)
        if (blocks[i].floor % 2 == step % 2) paintBlock(c, blocks[i]);
    } else {
      uint8_t active[3], n = 0;
      for (uint8_t f = 0; f < 3; ++f)
        if (c.floors[f].enabled && c.floors[f].count) active[n++] = f;
      if (!n) return;
      uint8_t index = step % n;
      if (c.houseMode == DOWN) index = n - 1 - index;
      if (c.houseMode == BOUNCE && n > 1) {
        index = step % (2 * n - 2);
        if (index >= n) index = 2 * n - 2 - index;
      }
      for (uint16_t i = 0; i < count; ++i)
        if (blocks[i].floor == active[index]) paintBlock(c, blocks[i]);
    }
  }
};
