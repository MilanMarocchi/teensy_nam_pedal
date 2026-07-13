#include "Protocol.h"

#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <unordered_map>

namespace {
std::vector<std::string> split(const std::string &value, char separator) {
  std::vector<std::string> parts;
  std::stringstream stream(value);
  std::string part;
  while (std::getline(stream, part, separator)) {
    if (!part.empty()) parts.push_back(part);
  }
  return parts;
}

float number(const std::unordered_map<std::string, std::string> &fields, const char *key, float fallback) {
  const auto it = fields.find(key);
  if (it == fields.end()) return fallback;
  char *end = nullptr;
  const float value = std::strtof(it->second.c_str(), &end);
  return end != it->second.c_str() && *end == '\0' ? value : fallback;
}

void range(const std::unordered_map<std::string, std::string> &fields, const char *key,
           std::array<float, 2> &target) {
  const auto it = fields.find(key);
  if (it == fields.end()) return;
  const auto values = split(it->second, ':');
  if (values.size() != 2) return;
  char *end = nullptr;
  const float lo = std::strtof(values[0].c_str(), &end);
  if (end == values[0].c_str() || *end != '\0') return;
  const float hi = std::strtof(values[1].c_str(), &end);
  if (end != values[1].c_str() && *end == '\0' && lo < hi) target = {lo, hi};
}
}

bool parseStateLine(const std::string &line, DeviceState &state) {
  if (line.rfind("STATE ", 0) != 0) return false;
  std::unordered_map<std::string, std::string> fields;
  std::stringstream stream(line.substr(6));
  std::string token;
  while (stream >> token) {
    const auto equals = token.find('=');
    if (equals != std::string::npos) fields[token.substr(0, equals)] = token.substr(equals + 1);
  }

  state.drive = number(fields, "drive", state.drive);
  state.output = number(fields, "output", state.output);
  state.gate = number(fields, "gate", state.gate);
  state.lowcut = number(fields, "lowcut", state.lowcut);
  state.presence = number(fields, "presence", state.presence);
  state.cab = number(fields, "cab", state.cab);
  range(fields, "driveRange", state.driveRange);
  range(fields, "presenceRange", state.presenceRange);
  range(fields, "outputRange", state.outputRange);
  state.inputPeak = number(fields, "in", state.inputPeak);
  state.outputPeak = number(fields, "out", state.outputPeak);
  state.cpu = number(fields, "cpu", state.cpu);
  state.maxCpu = number(fields, "max", state.maxCpu);
  state.testTone = number(fields, "test", state.testTone ? 1.0f : 0.0f) != 0.0f;
  state.bypass = number(fields, "bypass", state.bypass ? 1.0f : 0.0f) != 0.0f;
  state.modelReady = number(fields, "model", state.modelReady ? 1.0f : 0.0f) != 0.0f;
  state.modelIndex = static_cast<int>(number(fields, "modelIndex", static_cast<float>(state.modelIndex)));
  if (fields.count("modelName")) state.modelName = fields.at("modelName");
  if (fields.count("msg")) state.message = fields.at("msg");
  if (fields.count("chain")) state.chain = split(fields.at("chain"), ',');
  return true;
}

std::string chainCommand(const std::vector<std::string> &chain) {
  std::ostringstream out;
  out << "CHAIN";
  for (const auto &block : chain) out << ' ' << block;
  return out.str();
}

std::vector<std::string> patchCommands(const DeviceState &state) {
  std::vector<std::string> commands = {chainCommand(state.chain)};
  for (const auto &[name, values] : std::array<std::pair<const char *, std::array<float, 2>>, 3>{{
           {"drive", state.driveRange}, {"presence", state.presenceRange}, {"output", state.outputRange}}}) {
    std::ostringstream command;
    command << "RANGE " << name << ' ' << std::fixed << std::setprecision(3) << values[0] << ' ' << values[1];
    commands.push_back(command.str());
  }
  const std::array<std::pair<const char *, float>, 6> values = {{{"drive", state.drive},
      {"output", state.output}, {"gate", state.gate}, {"lowcut", state.lowcut},
      {"presence", state.presence}, {"cab", state.cab}}};
  for (const auto &[name, value] : values) {
    std::ostringstream command;
    command << "SET " << name << ' ' << std::fixed << std::setprecision(3) << value;
    commands.push_back(command.str());
  }
  commands.push_back(std::string("SET test ") + (state.testTone ? "1" : "0"));
  commands.push_back(std::string("SET bypass ") + (state.bypass ? "1" : "0"));
  return commands;
}
