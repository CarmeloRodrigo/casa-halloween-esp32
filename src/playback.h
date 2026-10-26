#pragma once
#include "lighting.h"
#include "language.h"

// Playback is transient: children's controls never overwrite the saved setup.
class Playback {
 public:
  void fromSetup(const Config &c) {
    setupPlayback = true;
    scene = 0;
    intro = false;
    for (uint8_t i = 0; i < 5; ++i) on[i] = c.enabled && c.plEnabled && c.props[i].enabled;
    for (uint8_t i = 0; i < 2; ++i) on[5+i] = c.enabled && c.wsEnabled && c.floors[i].enabled && c.floors[i].count;
    resetPending = true;
  }
  void start(uint8_t id, uint32_t now) {
    setupPlayback = false;
    for (uint8_t i = 0; i < 7; ++i) nightStart[i] = on[i];
    scene = id;
    started = now;
    intro = true;
    resetPending = true;
  }
  void manual(uint8_t target, bool value) {
    setupPlayback = false;
    scene = 0;
    intro = false;
    on[target] = value;
    resetPending = true;
  }
  void off() {
    setupPlayback = false;
    scene = 0;
    intro = false;
    for (auto &value : on) value = false;
    resetPending = true;
  }
  bool takeReset() { bool value = resetPending; resetPending = false; return value; }
  uint8_t sceneId() const { return scene; }
  bool isIntro() const { return intro; }
  bool isOn(uint8_t target) const { return on[target]; }

  Config frame(const Config &base, uint32_t now) {
    if (setupPlayback) return base;
    Config c = base;
    uint8_t gain[7];
    for (uint8_t i = 0; i < 7; ++i) gain[i] = on[i] ? 255 : 0;
    if (scene) {
      const uint32_t elapsed = now - started;
      const bool wasIntro = intro;
      if (scene == 1) { // Blackout, pumpkin, lanterns, full house, configured program.
        for (auto &g : gain) g = 0;
        gain[4] = fade(elapsed, 600, 250);
        gain[2] = fade(elapsed, 1400, 2000);
        gain[3] = fade(elapsed, 3500, 2000);
        gain[5] = gain[6] = fade(elapsed, 5700, 1800);
        intro = elapsed < 7500;
      } else if (scene == 2) { // The cauldron wakes up the rest of the house.
        gain[1] = fade(elapsed, 400, 1400);
        gain[0] = fade(elapsed, 1900, 1600);
        gain[4] = fade(elapsed, 3600, 700);
        gain[2] = gain[3] = fade(elapsed, 4400, 1500);
        gain[5] = gain[6] = fade(elapsed, 6100, 1800);
        intro = elapsed < 7900;
      } else if (scene == 3) {
        for (uint8_t i = 0; i < 5; ++i) gain[i] = fade(elapsed, 100, 1300);
        gain[5] = gain[6] = fade(elapsed, 1500, 1500);
        intro = elapsed < 3000;
      } else if (scene == 4) {
        const uint8_t remaining = 255 - fade(elapsed, 0, 4000);
        for (uint8_t i = 0; i < 7; ++i) gain[i] = nightStart[i] ? remaining : 0;
        intro = elapsed < 4000;
        if (!intro) scene = 0;
      }
      if (wasIntro && !intro) resetPending = true;
    }
    for (uint8_t i = 0; i < 7; ++i) on[i] = gain[i] > 0;
    // A zero-length floor is never reported as lit.
    for (uint8_t i = 0; i < 2; ++i) if (!base.floors[i].count) on[5+i] = false;
    c.enabled = true;
    c.plEnabled = c.wsEnabled = true;
    for (uint8_t i = 0; i < 5; ++i) {
      c.props[i].enabled = on[i];
      c.props[i].brightness = static_cast<uint16_t>(base.props[i].brightness) * gain[i] / 255;
    }
    for (uint8_t i = 0; i < 2; ++i) c.floors[i].enabled = on[5+i];
    c.floors[2].enabled = false;
    c.wsBrightness = static_cast<uint16_t>(base.wsBrightness) * (gain[5] > gain[6] ? gain[5] : gain[6]) / 255;
    if (!scene || (intro && scene != 4)) {
      c.houseMode = SOLID;
      c.cycleColors = false;
    }
    return c;
  }

  const char *message(uint32_t now) const {
    const uint32_t t = now - started;
    if (scene == 1 && intro) {
      if (t < 600) return UI_TEXT("Shhh… la casa duerme", "Shhh… the house is sleeping");
      if (t < 1400) return UI_TEXT("¡La calabaza despierta!", "The pumpkin is waking up!");
      if (t < 3500) return UI_TEXT("Se enciende el farol uno", "Lantern one lights up");
      if (t < 5700) return UI_TEXT("Ahora, el farol dos", "Now lantern two");
      return UI_TEXT("¡La casa se ilumina!", "The house lights up!");
    }
    if (scene == 2 && intro) {
      if (t < 1900) return UI_TEXT("El fuego despierta", "The fire wakes up");
      if (t < 3600) return UI_TEXT("La poción hace magia", "The potion works its magic");
      return UI_TEXT("¡La magia llega a la casa!", "Magic reaches the house!");
    }
    if (scene == 3 && intro) return UI_TEXT("¡Empieza la fiesta!", "Let the party begin!");
    if (scene == 4) return UI_TEXT("Buenas noches, casita", "Goodnight, little house");
    if (scene) return UI_TEXT("Las ventanas están jugando", "The windows are playing");
    for (const auto value : on) if (value) return UI_TEXT("Tú mandas: toca una luz", "Your turn: tap a light");
    return UI_TEXT("La casita está dormida", "The little house is sleeping");
  }

 private:
  uint8_t scene = 0;
  bool intro = false, resetPending = true, setupPlayback = true;
  bool on[7]{}, nightStart[7]{};
  uint32_t started = 0;
  static uint8_t fade(uint32_t elapsed, uint32_t start, uint32_t length) {
    if (elapsed <= start) return 0;
    if (elapsed - start >= length) return 255;
    return (elapsed - start) * 255 / length;
  }
};
