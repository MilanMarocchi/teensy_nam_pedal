#include "NamProcessor.h"

#include <arm_math.h>

namespace {
constexpr float kSampleRate = AUDIO_SAMPLE_RATE_EXACT;
constexpr float kBlockBudgetUs = 1000000.0f * AUDIO_BLOCK_SAMPLES / kSampleRate;

float clampf(float value, float lo, float hi) {
  if (value < lo) return lo;
  if (value > hi) return hi;
  return value;
}

void copyBuffer(float *dst, const float *src) {
  memcpy(dst, src, sizeof(float) * AUDIO_BLOCK_SAMPLES);
}
}

NamProcessor::NamProcessor() : AudioStream(1, inputQueueArray_) {}

void NamProcessor::setState(const AmpState &state) {
  __disable_irq();
  state_ = state;
  __enable_irq();
}

void NamProcessor::update() {
  audio_block_t *in = receiveReadOnly(0);
  audio_block_t *out = allocate();

  if (!out) {
    if (in) release(in);
    return;
  }

  if (!in) {
    memset(out->data, 0, sizeof(out->data));
    transmit(out);
    release(out);
    return;
  }

  const uint32_t start = micros();
  AmpState s = state_;
  float buffer_a[AUDIO_BLOCK_SAMPLES];
  float buffer_b[AUDIO_BLOCK_SAMPLES];
  float *current = buffer_a;
  float *next = buffer_b;

  const float hp_rc = 1.0f / (2.0f * PI * clampf(s.lowcutHz, 20.0f, 500.0f));
  const float hp_dt = 1.0f / kSampleRate;
  const float hp_alpha = hp_rc / (hp_rc + hp_dt);
  float block_input_peak = 0.0f;
  float block_output_peak = 0.0f;

  for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
    float x = static_cast<float>(in->data[i]) / 32768.0f;
    if (s.testTone) {
      x = 0.18f * sinf(test_phase_);
      test_phase_ += 2.0f * PI * 440.0f / kSampleRate;
      if (test_phase_ >= 2.0f * PI) test_phase_ -= 2.0f * PI;
    }
    block_input_peak = fmaxf(block_input_peak, fabsf(x));
    current[i] = x;
  }

  if (!s.bypass) {
    for (uint8_t blockIndex = 0; blockIndex < s.chainLength && blockIndex < kMaxFxChain; ++blockIndex) {
      switch (s.chain[blockIndex]) {
        case FX_GATE: {
          const float gate_linear = powf(10.0f, s.gateDb / 20.0f);
          for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
            next[i] = fabsf(current[i]) < gate_linear ? current[i] * 0.08f : current[i];
          }
          break;
        }
        case FX_LOWCUT: {
          for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
            const float hp = hp_alpha * (hp_state_ + current[i] - prev_x_);
            hp_state_ = hp;
            prev_x_ = current[i];
            next[i] = hp;
          }
          break;
        }
        case FX_DRIVE:
          for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) next[i] = current[i] * s.drive;
          break;
        case FX_AMP:
          if (engine_ && engine_->ready()) engine_->process(current, next, AUDIO_BLOCK_SAMPLES);
          else copyBuffer(next, current);
          break;
        case FX_CAB:
          for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
            cab_state_ += 0.18f * (current[i] - cab_state_);
            next[i] = current[i] * (1.0f - s.cab) + cab_state_ * s.cab;
          }
          break;
        case FX_PRESENCE:
          for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
            const float high = current[i] - presence_state_;
            presence_state_ += 0.08f * high;
            next[i] = current[i] + high * s.presence;
          }
          break;
        case FX_OUTPUT:
          for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) next[i] = current[i] * s.output;
          break;
        default:
          copyBuffer(next, current);
          break;
      }
      float *tmp = current;
      current = next;
      next = tmp;
    }
  }

  for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i) {
    float y = clampf(current[i], -1.0f, 1.0f);
    block_output_peak = fmaxf(block_output_peak, fabsf(y));
    out->data[i] = static_cast<int16_t>(y * 32767.0f);
  }

  input_peak_ = 0.85f * input_peak_ + 0.15f * block_input_peak;
  output_peak_ = 0.85f * output_peak_ + 0.15f * block_output_peak;

  const uint32_t elapsed = micros() - start;
  cpu_ = 100.0f * static_cast<float>(elapsed) / kBlockBudgetUs;
  if (cpu_ > max_cpu_) max_cpu_ = cpu_;

  transmit(out);
  release(out);
  release(in);
}
