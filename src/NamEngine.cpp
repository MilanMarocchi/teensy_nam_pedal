#include "NamEngine.h"

#ifndef NAM_ENGINE_DISABLED
#include "fender_deluxe_weights.h"
#include "rectifier_red_ts9_weights.h"
#endif

#include <SD.h>
#include <cmath>

namespace {
constexpr int kBlockSize = 128;
#ifndef NAM_ENGINE_DISABLED
constexpr int kPrewarmSamples = 6332;
constexpr int kEngineBlockSize = 48;

struct EmbeddedModel {
  const char *name;
  const float *weights;
  int count;
};

const EmbeddedModel kEmbeddedModels[] = {
    {"fender_deluxe_klon", kEmbeddedFenderWeights, kEmbeddedFenderWeightCount},
    {"rectifier_red_ts9", kEmbeddedRectifierRedTs9Weights, kEmbeddedRectifierRedTs9WeightCount},
};

constexpr uint8_t kEmbeddedModelCount = sizeof(kEmbeddedModels) / sizeof(kEmbeddedModels[0]);
constexpr int kSdWeightCount = 1871;
#endif
}

NamEngine::NamEngine() {
#ifndef NAM_ENGINE_DISABLED
  nam_init(&state_);
#endif
}

NamEngine::~NamEngine() = default;

void NamEngine::setError(const char *message) {
  strlcpy(last_error_, message, sizeof(last_error_));
}

bool NamEngine::loadFromSd(const char *path) {
#ifdef NAM_ENGINE_DISABLED
  (void)path;
  setError("no NAM model loaded");
  return false;
#else
  if (path && path[0]) {
    File file = SD.open(path, FILE_READ);
    if (file) {
      const uint32_t expected = kSdWeightCount * sizeof(float);
      if (file.size() != expected) {
        file.close();
        setError("SD model must be 1871 float32 weights");
        return false;
      }

      const int bytesRead = file.read(reinterpret_cast<uint8_t *>(sd_weights_), expected);
      file.close();
      if (bytesRead != static_cast<int>(expected)) {
        setError("failed to read SD model weights");
        return false;
      }

      for (int i = 0; i < kSdWeightCount; ++i) {
        if (!std::isfinite(sd_weights_[i])) {
          setError("SD model contains invalid float weights");
          return false;
        }
      }

      return loadWeights(sd_weights_, kSdWeightCount, path, 255);
    }
  }

  return loadEmbedded(current_model_);
#endif
}

bool NamEngine::loadEmbedded(uint8_t index) {
#ifdef NAM_ENGINE_DISABLED
  (void)index;
  setError("no NAM model loaded");
  return false;
#else
  if (index >= kEmbeddedModelCount) {
    setError("unknown embedded NAM model");
    return false;
  }

  return loadWeights(kEmbeddedModels[index].weights, kEmbeddedModels[index].count, kEmbeddedModels[index].name, index);
#endif
}

bool NamEngine::loadNext() {
#ifdef NAM_ENGINE_DISABLED
  setError("no NAM model loaded");
  return false;
#else
  const uint8_t next = current_model_ >= kEmbeddedModelCount ? 0 : (current_model_ + 1) % kEmbeddedModelCount;
  return loadEmbedded(next);
#endif
}

bool NamEngine::loadPrevious() {
#ifdef NAM_ENGINE_DISABLED
  setError("no NAM model loaded");
  return false;
#else
  const uint8_t current = current_model_ >= kEmbeddedModelCount ? 0 : current_model_;
  const uint8_t previous = current == 0 ? kEmbeddedModelCount - 1 : current - 1;
  return loadEmbedded(previous);
#endif
}

bool NamEngine::loadWeights(const float *weights, int count, const char *name, uint8_t index) {
#ifdef NAM_ENGINE_DISABLED
  (void)weights;
  (void)count;
  (void)name;
  (void)index;
  setError("no NAM model loaded");
  return false;
#else
  nam_init(&state_);
  if (nam_load_weights(weights, count) != 0) {
    model_ready_ = false;
    setError("NAM model weight mismatch");
    return false;
  }

  float zero_in[kBlockSize] = {};
  float zero_out[kBlockSize] = {};
  const float *inputs[1] = {zero_in};
  float *outputs[1] = {zero_out};
  for (int done = 0; done < kPrewarmSamples; done += kBlockSize) {
    const int frames = (kPrewarmSamples - done) < kBlockSize ? (kPrewarmSamples - done) : kBlockSize;
    nam_process(&state_, inputs, outputs, frames);
  }

  model_ready_ = true;
  current_model_ = index;
  strlcpy(current_model_name_, name ? name : "unnamed", sizeof(current_model_name_));
  snprintf(last_error_, sizeof(last_error_), "loaded %s", current_model_name_);
  return true;
#endif
}

const char *NamEngine::modelName() const {
#ifdef NAM_ENGINE_DISABLED
  return "disabled";
#else
  return current_model_name_;
#endif
}

uint8_t NamEngine::modelIndex() const {
#ifdef NAM_ENGINE_DISABLED
  return 0;
#else
  return current_model_;
#endif
}

uint8_t NamEngine::modelCount() const {
#ifdef NAM_ENGINE_DISABLED
  return 0;
#else
  return kEmbeddedModelCount;
#endif
}

void NamEngine::reset(double sample_rate, int max_block_size) {
#ifndef NAM_ENGINE_DISABLED
  (void)sample_rate;
  (void)max_block_size;
  if (model_ready_) {
    nam_reset(&state_);
  }
#else
  (void)sample_rate;
  (void)max_block_size;
#endif
}

void NamEngine::process(float *input, float *output, int frames) {
#ifdef NAM_ENGINE_DISABLED
  for (int i = 0; i < frames; ++i) {
    output[i] = input[i];
  }
  return;
#else
  if (!model_ready_) {
    for (int i = 0; i < frames; ++i) {
      output[i] = input[i];
    }
    return;
  }

  for (int done = 0; done < frames; done += kEngineBlockSize) {
    const int count = (frames - done) < kEngineBlockSize ? (frames - done) : kEngineBlockSize;
    const float *inputs[1] = {input + done};
    float *outputs[1] = {output + done};
    nam_process(&state_, inputs, outputs, count);
  }
#endif
}
