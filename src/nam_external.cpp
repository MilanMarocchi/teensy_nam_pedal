#ifdef F
#undef F
#endif
#ifdef B0
#undef B0
#endif
#ifdef B1
#undef B1
#endif
#ifdef B10
#undef B10
#endif
#ifdef B11
#undef B11
#endif

#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/activations.cpp"
#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/conv1d.cpp"
#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/convnet.cpp"
#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/dsp.cpp"
#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/lstm.cpp"
#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/ring_buffer.cpp"
#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/util.cpp"
#include "../external/nam-pedal/NeuralAmpModelerCore/NAM/wavenet.cpp"
#include "../external/nam-pedal/nam-binary-loader/namb/get_dsp_namb.cpp"

namespace nam {

void verify_config_version(const std::string) {}

std::unique_ptr<DSP> create_dsp(std::unique_ptr<ModelConfig> config, std::vector<float> weights,
                                const ModelMetadata &metadata) {
  auto out = config->create(std::move(weights), metadata.sample_rate);
  if (metadata.loudness.has_value()) out->SetLoudness(metadata.loudness.value());
  if (metadata.input_level.has_value()) out->SetInputLevel(metadata.input_level.value());
  if (metadata.output_level.has_value()) out->SetOutputLevel(metadata.output_level.value());
  out->prewarm();
  return out;
}

std::unique_ptr<ModelConfig> parse_model_config_json(const std::string &architecture, const nlohmann::json &config,
                                                     double sample_rate) {
  return ConfigParserRegistry::instance().parse(architecture, config, sample_rate);
}

std::unique_ptr<DSP> get_dsp(const nlohmann::json &) {
  throw std::runtime_error("JSON NAM loading is not available in the Teensy firmware; use .namb");
}

}  // namespace nam
