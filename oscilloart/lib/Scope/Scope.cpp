#include "Scope.h"

#include <driver/i2s.h>

void Scope::begin() {
  i2s_config_t config = {};
  config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  config.sample_rate = POINT_RATE;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  config.dma_buf_count = 4;
  config.dma_buf_len = 500;
  ESP_ERROR_CHECK(i2s_driver_install(I2S_NUM_0, &config, 0, nullptr));
  ESP_ERROR_CHECK(i2s_set_dac_mode(I2S_DAC_CHANNEL_BOTH_EN));
}

void Scope::clear() {
  lineCount = 0;
  changed = true;
}

void Scope::addLine(float x1, float y1, float x2, float y2) {
  if (lineCount < MAX_LINES) {
    lines[lineCount++] = {x1, y1, x2, y2};
    changed = true;
  }
}

void Scope::addSquare(float left, float bottom, float size) {
  float right = left + size;
  float top = bottom + size;
  addLine(left, bottom, right, bottom);
  addLine(right, bottom, right, top);
  addLine(right, top, left, top);
  addLine(left, top, left, bottom);
}

void Scope::addCircle(float cx, float cy, float radius, int segments) {
  for (int i = 0; i < segments; i++) {
    float a = 2 * PI * i / segments;
    float b = 2 * PI * (i + 1) / segments;
    addLine(cx + radius * cosf(a), cy + radius * sinf(a),
            cx + radius * cosf(b), cy + radius * sinf(b));
  }
}

float Scope::lengthOf(const Line &line) {
  return hypotf(line.x2 - line.x1, line.y2 - line.y1);
}

void Scope::setPoint(size_t index, float x, float y) {
  // The first sample goes to GPIO25, the second to GPIO26.
  // The DAC uses only the upper 8 bits of each sample.
  uint16_t xSample = (uint16_t)constrain(lroundf(x), 0L, 255L) << 8;
  uint16_t ySample = (uint16_t)constrain(lroundf(y), 0L, 255L) << 8;
  frame[index * 2] = xSample;
  frame[index * 2 + 1] = ySample;
}

// Spreads the points evenly along all lines, so every line is equally bright
void Scope::renderFrame() {
  float total = 0;
  for (size_t i = 0; i < lineCount; i++) total += lengthOf(lines[i]);
  if (total <= 0) return;

  size_t current = 0;
  float lineStart = 0;
  for (size_t i = 0; i < FRAME_POINTS; i++) {
    float position = total * i / FRAME_POINTS;
    while (current + 1 < lineCount && position >= lineStart + lengthOf(lines[current])) {
      lineStart += lengthOf(lines[current]);
      current++;
    }
    const Line &line = lines[current];
    float length = lengthOf(line);
    float t = length > 0 ? (position - lineStart) / length : 0;
    setPoint(i, line.x1 + (line.x2 - line.x1) * t, line.y1 + (line.y2 - line.y1) * t);
  }
}

void Scope::show() {
  if (changed) {
    renderFrame();
    changed = false;
  }
  size_t written;
  i2s_write(I2S_NUM_0, frame, sizeof(frame), &written, portMAX_DELAY);
}
