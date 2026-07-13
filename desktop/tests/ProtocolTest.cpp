#include "Protocol.h"

#include <cassert>
#include <iostream>

int main() {
  DeviceState state;
  assert(!parseStateLine("BOOT sd=1", state));
  assert(parseStateLine("STATE drive=1.250 output=0.720 gate=-64 lowcut=95 presence=0.2 cab=0.4 driveRange=0.5:2.5 presenceRange=-0.4:0.6 outputRange=0.3:1.2 chain=gate,drive,amp,output test=1 bypass=0 model=1 modelIndex=1 modelName=rectifier in=0.12 out=0.3 cpu=37.2 max=42.1 msg=loaded", state));
  assert(state.drive == 1.25f && state.output == 0.72f);
  assert(state.modelReady && !state.bypass && state.testTone);
  assert(state.modelIndex == 1 && state.modelName == "rectifier");
  assert(state.chain.size() == 4 && state.chain[2] == "amp");
  assert(state.driveRange[0] == 0.5f && state.driveRange[1] == 2.5f);
  assert(chainCommand(state.chain) == "CHAIN gate drive amp output");
  const auto commands = patchCommands(state);
  assert(commands.size() == 12);
  assert(commands.front() == "CHAIN gate drive amp output");
  assert(commands.back() == "SET bypass 0");
  std::cout << "PASS protocol_test\n";
}
