#include <Arduino.h>
#include <Audio.h>
#include <SD.h>
#include <SPI.h>
#include <Wire.h>

#include <BALibrary.h>

#include "NamEngine.h"
#include "NamProcessor.h"

using namespace BALibrary;

AudioInputI2S audioIn;
AudioMixer4 inputMixer;
NamProcessor namProcessor;
AudioOutputI2S audioOut;
AudioConnection patchInL(audioIn, 0, inputMixer, 0);
AudioConnection patchInR(audioIn, 1, inputMixer, 1);
AudioConnection patchIn(inputMixer, 0, namProcessor, 0);
AudioConnection patchOutL(namProcessor, 0, audioOut, 0);
AudioConnection patchOutR(namProcessor, 0, audioOut, 1);
BAAudioControlWM8731 codec;
BAPhysicalControls controls(BA_EXPAND_NUM_SW, BA_EXPAND_NUM_POT, BA_EXPAND_NUM_ENC, BA_EXPAND_NUM_LED);

NamEngine namEngine;
AmpState ampState;

namespace {
constexpr char kModelPath[] = "/model.a2n";
constexpr int kPotCalibMin = 8;
constexpr int kPotCalibMax = 1016;
constexpr bool kPotSwapDirection = true;
char lineBuffer[160];
uint8_t lineLength = 0;
uint32_t lastStateMs = 0;
unsigned gainPotHandle = 0;
unsigned tonePotHandle = 0;
unsigned outputPotHandle = 0;
unsigned previousAmpSwitchHandle = 0;
unsigned nextAmpSwitchHandle = 0;
unsigned fenderLedHandle = 0;
unsigned rectifierLedHandle = 0;
bool controlsReady = false;

const char *fxName(FxBlock block) {
  switch (block) {
    case FX_GATE: return "gate";
    case FX_LOWCUT: return "lowcut";
    case FX_DRIVE: return "drive";
    case FX_AMP: return "amp";
    case FX_CAB: return "cab";
    case FX_PRESENCE: return "presence";
    case FX_OUTPUT: return "output";
    default: return "unknown";
  }
}

bool parseFxName(const char *name, FxBlock *block) {
  if (!name || !block) return false;
  if (strcmp(name, "gate") == 0) *block = FX_GATE;
  else if (strcmp(name, "lowcut") == 0) *block = FX_LOWCUT;
  else if (strcmp(name, "drive") == 0) *block = FX_DRIVE;
  else if (strcmp(name, "amp") == 0 || strcmp(name, "nam") == 0) *block = FX_AMP;
  else if (strcmp(name, "cab") == 0 || strcmp(name, "ir") == 0) *block = FX_CAB;
  else if (strcmp(name, "presence") == 0) *block = FX_PRESENCE;
  else if (strcmp(name, "output") == 0) *block = FX_OUTPUT;
  else return false;
  return true;
}

void printState() {
  Serial.print("STATE drive=");
  Serial.print(ampState.drive, 3);
  Serial.print(" output=");
  Serial.print(ampState.output, 3);
  Serial.print(" gate=");
  Serial.print(ampState.gateDb, 1);
  Serial.print(" lowcut=");
  Serial.print(ampState.lowcutHz, 1);
  Serial.print(" presence=");
  Serial.print(ampState.presence, 2);
  Serial.print(" cab=");
  Serial.print(ampState.cab, 2);
  Serial.print(" chain=");
  for (uint8_t i = 0; i < ampState.chainLength; ++i) {
    if (i > 0) Serial.print(",");
    Serial.print(fxName(ampState.chain[i]));
  }
  Serial.print(" test=");
  Serial.print(ampState.testTone ? 1 : 0);
  Serial.print(" bypass=");
  Serial.print(ampState.bypass ? 1 : 0);
  Serial.print(" model=");
  Serial.print(namEngine.ready() ? 1 : 0);
  Serial.print(" modelIndex=");
  Serial.print(namEngine.modelIndex());
  Serial.print(" modelName=");
  Serial.print(namEngine.modelName());
  Serial.print(" in=");
  Serial.print(namProcessor.inputPeak(), 3);
  Serial.print(" out=");
  Serial.print(namProcessor.outputPeak(), 3);
  Serial.print(" cpu=");
  Serial.print(namProcessor.cpuPercent(), 1);
  Serial.print(" max=");
  Serial.print(namProcessor.maxCpuPercent(), 1);
  Serial.print(" msg=");
  Serial.println(namEngine.lastError());
}

float parseFloatValue(const char *value, float fallback) {
  if (!value) return fallback;
  return strtof(value, nullptr);
}

void applyState() {
  ampState.drive = constrain(ampState.drive, 0.0f, 4.0f);
  ampState.output = constrain(ampState.output, 0.0f, 1.5f);
  ampState.gateDb = constrain(ampState.gateDb, -96.0f, -24.0f);
  ampState.lowcutHz = constrain(ampState.lowcutHz, 20.0f, 500.0f);
  ampState.presence = constrain(ampState.presence, -1.0f, 1.0f);
  ampState.cab = constrain(ampState.cab, 0.0f, 1.0f);
  ampState.chainLength = constrain(ampState.chainLength, 1, kMaxFxChain);
  namProcessor.setState(ampState);
}

void updateModelLeds() {
  if (!controlsReady) return;
  controls.setOutput(fenderLedHandle, namEngine.modelIndex() == 0);
  controls.setOutput(rectifierLedHandle, namEngine.modelIndex() == 1);
}

void setParam(const char *name, const char *value) {
  if (!name || !value) return;

  if (strcmp(name, "drive") == 0) ampState.drive = parseFloatValue(value, ampState.drive);
  else if (strcmp(name, "output") == 0) ampState.output = parseFloatValue(value, ampState.output);
  else if (strcmp(name, "gate") == 0) ampState.gateDb = parseFloatValue(value, ampState.gateDb);
  else if (strcmp(name, "lowcut") == 0) ampState.lowcutHz = parseFloatValue(value, ampState.lowcutHz);
  else if (strcmp(name, "presence") == 0) ampState.presence = parseFloatValue(value, ampState.presence);
  else if (strcmp(name, "cab") == 0) ampState.cab = parseFloatValue(value, ampState.cab);
  else if (strcmp(name, "test") == 0) ampState.testTone = atoi(value) != 0;
  else if (strcmp(name, "bypass") == 0) ampState.bypass = atoi(value) != 0;

  applyState();
}

void setChainFromTokens() {
  AmpState next = ampState;
  next.chainLength = 0;

  char *token = strtok(nullptr, " \t,>");
  while (token && next.chainLength < kMaxFxChain) {
    FxBlock block;
    if (parseFxName(token, &block)) {
      next.chain[next.chainLength++] = block;
    }
    token = strtok(nullptr, " \t,>");
  }

  if (next.chainLength > 0) {
    ampState = next;
    applyState();
  }
}

bool loadModelByArg(const char *arg) {
  if (!arg || strcmp(arg, "NEXT") == 0 || strcmp(arg, "next") == 0) {
    return namEngine.loadNext();
  }
  if (strcmp(arg, "PREV") == 0 || strcmp(arg, "prev") == 0 || strcmp(arg, "previous") == 0) {
    return namEngine.loadPrevious();
  }
  if (strcmp(arg, "0") == 0 || strcmp(arg, "fender") == 0 || strcmp(arg, "deluxe") == 0) {
    return namEngine.loadEmbedded(0);
  }
  if (strcmp(arg, "1") == 0 || strcmp(arg, "rectifier") == 0 || strcmp(arg, "recto") == 0 ||
      strcmp(arg, "rev") == 0 || strcmp(arg, "metal") == 0) {
    return namEngine.loadEmbedded(1);
  }
  return namEngine.loadFromSd(arg);
}

bool switchAmp(bool next) {
  AudioNoInterrupts();
  const bool ok = next ? namEngine.loadNext() : namEngine.loadPrevious();
  AudioInterrupts();
  ampState.bypass = !ok;
  applyState();
  updateModelLeds();
  return ok;
}

void configurePhysicalControls() {
  previousAmpSwitchHandle = controls.addSwitch(BA_EXPAND_SW1_PIN);
  nextAmpSwitchHandle = controls.addSwitch(BA_EXPAND_SW2_PIN);
  pinMode(BA_EXPAND_SW1_PIN, INPUT_PULLUP);
  pinMode(BA_EXPAND_SW2_PIN, INPUT_PULLUP);
  gainPotHandle = controls.addPot(BA_EXPAND_POT1_PIN, kPotCalibMin, kPotCalibMax, kPotSwapDirection);
  tonePotHandle = controls.addPot(BA_EXPAND_POT2_PIN, kPotCalibMin, kPotCalibMax, kPotSwapDirection);
  outputPotHandle = controls.addPot(BA_EXPAND_POT3_PIN, kPotCalibMin, kPotCalibMax, kPotSwapDirection);
  fenderLedHandle = controls.addOutput(BA_EXPAND_LED1_PIN);
  rectifierLedHandle = controls.addOutput(BA_EXPAND_LED2_PIN);
  controlsReady = true;

  float ignored = 0.0f;
  for (int i = 0; i < 16; ++i) {
    controls.checkPotValue(gainPotHandle, ignored);
    controls.checkPotValue(tonePotHandle, ignored);
    controls.checkPotValue(outputPotHandle, ignored);
    delay(2);
  }
}

void pollPhysicalControls() {
  if (!controlsReady) return;

  bool changed = false;
  float value = 0.0f;
  if (controls.checkPotValue(gainPotHandle, value)) {
    ampState.drive = 0.35f + value * 2.65f;
    changed = true;
  }
  if (controls.checkPotValue(tonePotHandle, value)) {
    ampState.presence = -0.65f + value * 1.3f;
    changed = true;
  }
  if (controls.checkPotValue(outputPotHandle, value)) {
    ampState.output = 0.20f + value * 1.30f;
    changed = true;
  }

  if (changed) {
    applyState();
  }

  if (controls.isSwitchToggled(previousAmpSwitchHandle)) {
    switchAmp(false);
    printState();
  }
  if (controls.isSwitchToggled(nextAmpSwitchHandle)) {
    switchAmp(true);
    printState();
  }
}

void handleLine(char *line) {
  char *cmd = strtok(line, " \t");
  if (!cmd) return;

  if (strcmp(cmd, "SET") == 0) {
    char *name = strtok(nullptr, " \t");
    char *value = strtok(nullptr, " \t");
    setParam(name, value);
    printState();
  } else if (strcmp(cmd, "CHAIN") == 0) {
    setChainFromTokens();
    printState();
  } else if (strcmp(cmd, "LOAD") == 0) {
    const char *path = strtok(nullptr, " \t");
    AudioNoInterrupts();
    const bool ok = namEngine.loadFromSd(path ? path : kModelPath);
    AudioInterrupts();
    ampState.bypass = !ok;
    applyState();
    printState();
  } else if (strcmp(cmd, "MODEL") == 0) {
    const char *arg = strtok(nullptr, " \t");
    AudioNoInterrupts();
    const bool ok = loadModelByArg(arg);
    AudioInterrupts();
    ampState.bypass = !ok;
    applyState();
    updateModelLeds();
    printState();
  } else if (strcmp(cmd, "BYPASS") == 0) {
    ampState.bypass = !ampState.bypass;
    applyState();
    printState();
  } else if (strcmp(cmd, "GET") == 0) {
    printState();
  }
}

void pollSerial() {
  while (Serial.available()) {
    char c = static_cast<char>(Serial.read());
    if (c == '\r') continue;
    if (c == '\n') {
      lineBuffer[lineLength] = '\0';
      handleLine(lineBuffer);
      lineLength = 0;
      continue;
    }
    if (lineLength < sizeof(lineBuffer) - 1) {
      lineBuffer[lineLength++] = c;
    }
  }
}
}

void setup() {
  Serial.begin(115200);

  TGA_PRO_MKII_REV1(0);
  delay(5);
  configurePhysicalControls();

  AudioMemory(32);

  codec.disable();
  delay(100);
  codec.enable();
  codec.setHeadphoneVolume(0.9f);
  codec.setLeftInputGain(0x08);
  codec.setRightInputGain(0x08);
  codec.setLeftInMute(false);
  codec.setRightInMute(false);
  codec.setDacMute(false);

  inputMixer.gain(0, 0.25f);
  inputMixer.gain(1, 0.0f);

  namProcessor.setEngine(&namEngine);
  applyState();

  if (!SD.begin(BUILTIN_SDCARD)) {
    Serial.println("BOOT sd=0");
  } else {
    Serial.println("BOOT sd=1");
  }

  if (namEngine.loadFromSd(kModelPath)) {
    ampState.bypass = false;
    applyState();
  }
  updateModelLeds();

  printState();
}

void loop() {
  pollSerial();
  pollPhysicalControls();

  const uint32_t now = millis();
  if (now - lastStateMs > 1000) {
    printState();
    lastStateMs = now;
  }
}
