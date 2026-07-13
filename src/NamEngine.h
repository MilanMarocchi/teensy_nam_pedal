#pragma once

#include <cstdint>

#ifndef NAM_ENGINE_DISABLED
extern "C" {
#include "nam_model.h"
}
#endif

class NamEngine {
public:
  NamEngine();
  ~NamEngine();

  bool loadFromSd(const char *path);
  bool loadEmbedded(uint8_t index);
  bool loadNext();
  bool loadPrevious();
  bool ready() const {
#ifdef NAM_ENGINE_DISABLED
    return false;
#else
    return model_ready_;
#endif
  }
  const char *lastError() const { return last_error_; }
  const char *modelName() const;
  uint8_t modelIndex() const;
  uint8_t modelCount() const;

  void process(float *input, float *output, int frames);
  void reset(double sample_rate, int max_block_size);

private:
  void setError(const char *message);
  bool loadWeights(const float *weights, int count, const char *name, uint8_t index);

#ifndef NAM_ENGINE_DISABLED
  nam_state_t state_;
  bool model_ready_ = false;
  uint8_t current_model_ = 0;
  char current_model_name_[64] = "none";
  float sd_weights_[1871] = {};
#endif
  char last_error_[96] = "no model loaded";
};
