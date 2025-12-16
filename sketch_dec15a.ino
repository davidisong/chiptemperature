#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

// OLED: SSD1306, 64x48, I2C
U8G2_SSD1306_64X48_ER_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// Display dimensions
const uint8_t DISPLAY_WIDTH  = 64;
const uint8_t DISPLAY_HEIGHT = 48;

// Graph area
const uint8_t GRAPH_HEIGHT   = 30;
const uint8_t GRAPH_BOTTOM_Y = GRAPH_HEIGHT - 1;

// Text area
const uint8_t TEXT_BASELINE_Y = GRAPH_HEIGHT + 10;

// Temperature buffer
float tempBuffer[DISPLAY_WIDTH];
uint8_t headIndex = 0;
bool bufferFilled = false;

// Graph scaling
float minTemp = 20.00f;
float maxTemp = 40.00f;

// Timing
const unsigned long SAMPLE_INTERVAL_MS = 1000;
unsigned long lastSampleMillis = 0;

// Read internal temperature
float readInternalTemperatureC() {
  return temperatureRead();  // returns °C
}

void addSample(float temp) {
  tempBuffer[headIndex] = temp;
  headIndex = (headIndex + 1) % DISPLAY_WIDTH;
  if (headIndex == 0) bufferFilled = true;
}

void updateMinMax() {
  float tMin = 1000.0f;
  float tMax = -1000.0f;
  uint8_t count = bufferFilled ? DISPLAY_WIDTH : headIndex;
  if (count == 0) return;

  for (uint8_t i = 0; i < count; i++) {
    float t = tempBuffer[i];
    if (t < tMin) tMin = t;
    if (t > tMax) tMax = t;
  }

  if (fabs(tMax - tMin) < 0.5f) tMax = tMin + 0.5f;
  minTemp = tMin-2;
  maxTemp = tMax+2;
}

int tempToY(float temp) {
  float norm = (temp - minTemp) / (maxTemp - minTemp);
  norm = constrain(norm, 0.0f, 1.0f);
  return GRAPH_BOTTOM_Y - (int)(norm * (GRAPH_HEIGHT - 1));
}

void drawGraph() {
  u8g2.drawFrame(0, 0, DISPLAY_WIDTH, GRAPH_HEIGHT);
  uint8_t count = bufferFilled ? DISPLAY_WIDTH : headIndex;
  if (count < 2) return;

  for (uint8_t x = 0; x < count - 1; x++) {
    int i1 = (headIndex - 1 - (count - 1 - x) + DISPLAY_WIDTH) % DISPLAY_WIDTH;
    int i2 = (headIndex - 1 - (count - 2 - x) + DISPLAY_WIDTH) % DISPLAY_WIDTH;
    int y1 = tempToY(tempBuffer[i1]);
    int y2 = tempToY(tempBuffer[i2]);
    u8g2.drawLine(x, y1, x + 1, y2);
  }
}

void drawTemperatureText(float currentTemp) {
  u8g2.setFont(u8g2_font_5x8_tf);
  char buf[24];
  snprintf(buf, sizeof(buf), "T=%.1fC", currentTemp);
  u8g2.drawStr(0, TEXT_BASELINE_Y, buf);

  char buf2[24];
  snprintf(buf2, sizeof(buf2), "-=%.1f +=%.1f", minTemp, maxTemp);
  u8g2.drawStr(0, TEXT_BASELINE_Y + 8, buf2);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  u8g2.begin();
  for (uint8_t i = 0; i < DISPLAY_WIDTH; i++) tempBuffer[i] = 0.0f;
  lastSampleMillis = millis();
}

void loop() {
  unsigned long now = millis();
  if (now - lastSampleMillis >= SAMPLE_INTERVAL_MS) {
    lastSampleMillis = now;
    float tempC = readInternalTemperatureC();
    addSample(tempC);
    updateMinMax();
    Serial.printf("Temp = %.1f C\n", tempC);
  }

  u8g2.clearBuffer();
  float currentTemp = (bufferFilled || headIndex > 0)
                      ? tempBuffer[(headIndex + DISPLAY_WIDTH - 1) % DISPLAY_WIDTH]
                      : 0.0f;
  drawGraph();
  drawTemperatureText(currentTemp);
  u8g2.sendBuffer();
  delay(20);
}
