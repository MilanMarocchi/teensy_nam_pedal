#pragma once

#include <array>
#include <string>
#include <vector>

struct DeviceState {
  float drive = 0.7f;
  float output = 0.85f;
  float gate = -72.0f;
  float lowcut = 80.0f;
  float presence = 0.0f;
  float cab = 0.0f;
  std::array<float, 2> driveRange = {0.35f, 3.0f};
  std::array<float, 2> presenceRange = {-0.65f, 0.65f};
  std::array<float, 2> outputRange = {0.2f, 1.5f};
  float inputPeak = 0.0f;
  float outputPeak = 0.0f;
  float cpu = 0.0f;
  float maxCpu = 0.0f;
  bool testTone = false;
  bool bypass = true;
  bool modelReady = false;
  int modelIndex = 0;
  std::string modelName = "none";
  std::string message = "waiting for device";
  std::vector<std::string> chain = {"lowcut", "drive", "amp", "output"};
};

bool parseStateLine(const std::string &line, DeviceState &state);
std::string chainCommand(const std::vector<std::string> &chain);
std::vector<std::string> patchCommands(const DeviceState &state);
