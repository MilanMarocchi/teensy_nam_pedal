#pragma once

#include <Audio.h>
#include "NamEngine.h"

enum FxBlock : uint8_t {
  FX_GATE = 0,
  FX_LOWCUT,
  FX_DRIVE,
  FX_AMP,
  FX_CAB,
  FX_PRESENCE,
  FX_OUTPUT,
};

constexpr uint8_t kMaxFxChain = 8;

struct AmpState {
  float drive = 0.7f;
  float output = 0.85f;
  float gateDb = -72.0f;
  float lowcutHz = 80.0f;
  float presence = 0.0f;
  float cab = 0.0f;
  float driveMin = 0.35f;
  float driveMax = 3.0f;
  float presenceMin = -0.65f;
  float presenceMax = 0.65f;
  float outputMin = 0.2f;
  float outputMax = 1.5f;
  FxBlock chain[kMaxFxChain] = {FX_LOWCUT, FX_DRIVE, FX_AMP, FX_OUTPUT};
  uint8_t chainLength = 4;
  bool testTone = false;
  bool bypass = true;
};

class NamProcessor : public AudioStream {
public:
  NamProcessor();

  void update() override;
  void setEngine(NamEngine *engine) { engine_ = engine; }
  void setState(const AmpState &state);
  AmpState state() const { return state_; }
  float cpuPercent() const { return cpu_; }
  float maxCpuPercent() const { return max_cpu_; }
  float inputPeak() const { return input_peak_; }
  float outputPeak() const { return output_peak_; }

private:
  audio_block_t *inputQueueArray_[1];
  NamEngine *engine_ = nullptr;
  AmpState state_;
  float hp_state_ = 0.0f;
  float prev_x_ = 0.0f;
  float presence_state_ = 0.0f;
  float cab_state_ = 0.0f;
  float test_phase_ = 0.0f;
  float input_peak_ = 0.0f;
  float output_peak_ = 0.0f;
  float cpu_ = 0.0f;
  float max_cpu_ = 0.0f;
};
