#ifdef PL_ONLY_DIAGNOSTIC
#include <Arduino.h>
#include <driver/rmt.h>

// Direct PL9823 pulses: 0 = 350 ns high / 1350 ns low;
// 1 = 1350 ns high / 350 ns low, followed by 80 us reset.
constexpr gpio_num_t TEST_PIN = GPIO_NUM_23;
constexpr rmt_channel_t CHANNEL = RMT_CHANNEL_0;
const uint32_t colors[] = {0x3C0000, 0x003C00, 0x00003C, 0};
const char *names[] = {"ROJO", "VERDE", "AZUL", "APAGADO"};
uint8_t phase = 0;
uint32_t lastPhase = 0, lastShow = 0;

void sendColor(uint32_t color) {
  rmt_item32_t pulses[25]{};
  for (uint8_t i = 0; i < 24; ++i) {
    const bool bit = (color & (1UL << (23 - i))) != 0;
    pulses[i].level0 = 1;
    pulses[i].duration0 = bit ? 54 : 14;
    pulses[i].level1 = 0;
    pulses[i].duration1 = bit ? 14 : 54;
  }
  pulses[24].level0 = pulses[24].level1 = 0;
  pulses[24].duration0 = pulses[24].duration1 = 1600;
  ESP_ERROR_CHECK(rmt_write_items(CHANNEL, pulses, 25, true));
}
void setup() {
  Serial.begin(115200);
  rmt_config_t tx = RMT_DEFAULT_CONFIG_TX(TEST_PIN, CHANNEL);
  tx.clk_div = 2; // 80 MHz / 2: one tick = 25 ns.
  tx.tx_config.idle_output_en = true;
  tx.tx_config.idle_level = RMT_IDLE_LEVEL_LOW;
  ESP_ERROR_CHECK(rmt_config(&tx));
  ESP_ERROR_CHECK(rmt_driver_install(CHANNEL, 0, 0));
  sendColor(0);
  delay(500);
  Serial.println("PRUEBA PL9823 RMT DIRECTO: GPIO23, sin FastLED ni Wi-Fi.");
  Serial.println(names[phase]);
  sendColor(colors[phase]);
  lastPhase = lastShow = millis();
}
void loop() {
  const uint32_t now = millis();
  if (now - lastPhase >= 2000) {
    lastPhase = now;
    phase = (phase + 1) % 4;
    Serial.println(names[phase]);
  }
  if (now - lastShow >= 100) {
    lastShow = now;
    sendColor(colors[phase]);
  }
  delay(1);
}
#endif
