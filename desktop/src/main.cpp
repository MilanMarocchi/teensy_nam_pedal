#include "Protocol.h"
#include "SerialPort.h"

#include <SDL.h>
#include <SDL_opengl.h>
#include <imgui.h>
#include <imgui_impl_opengl2.h>
#include <imgui_impl_sdl2.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

namespace {
struct App {
  SerialPort serial;
  DeviceState state;
  std::vector<std::string> ports;
  std::vector<std::string> sdModels;
  std::vector<std::string> log;
  int selectedPort = 0;
  char sdPath[128] = "/model.a2n";
  std::chrono::steady_clock::time_point lastRefresh{};

  void addLog(const std::string &line) {
    log.push_back(line);
    if (log.size() > 200) log.erase(log.begin(), log.begin() + 50);
  }

  void send(const std::string &command) {
    std::string error;
    if (!serial.writeLine(command, error)) addLog("! " + error);
    else addLog("> " + command);
  }

  void poll() {
    std::string error;
    for (const auto &line : serial.readLines(error)) {
      if (!parseStateLine(line, state)) {
        if (line.rfind("MODELFILE path=", 0) == 0) {
          const auto end = line.find(' ', 15);
          const std::string path = line.substr(15, end - 15);
          if (std::find(sdModels.begin(), sdModels.end(), path) == sdModels.end()) sdModels.push_back(path);
        }
        addLog("< " + line);
      }
    }
    if (!error.empty()) addLog("! " + error);
  }

  void refreshPorts() {
    ports = SerialPort::availablePorts();
    if (selectedPort >= static_cast<int>(ports.size())) selectedPort = 0;
    lastRefresh = std::chrono::steady_clock::now();
  }
};

void helpMarker(const char *text) {
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text);
}

void setStyle() {
  ImGuiStyle &style = ImGui::GetStyle();
  style.WindowRounding = 0.0f;
  style.ChildRounding = 6.0f;
  style.FrameRounding = 5.0f;
  style.PopupRounding = 5.0f;
  style.ScrollbarRounding = 5.0f;
  style.GrabRounding = 4.0f;
  style.TabRounding = 5.0f;
  style.FramePadding = ImVec2(9, 6);
  style.ItemSpacing = ImVec2(9, 8);
  style.WindowPadding = ImVec2(14, 14);
  auto &c = style.Colors;
  c[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.061f, 0.066f, 1.0f);
  c[ImGuiCol_ChildBg] = ImVec4(0.075f, 0.082f, 0.088f, 1.0f);
  c[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.13f, 0.14f, 1.0f);
  c[ImGuiCol_FrameBgHovered] = ImVec4(0.17f, 0.18f, 0.19f, 1.0f);
  c[ImGuiCol_FrameBgActive] = ImVec4(0.20f, 0.21f, 0.22f, 1.0f);
  c[ImGuiCol_Button] = ImVec4(0.16f, 0.17f, 0.18f, 1.0f);
  c[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.25f, 0.26f, 1.0f);
  c[ImGuiCol_ButtonActive] = ImVec4(0.32f, 0.33f, 0.34f, 1.0f);
  c[ImGuiCol_Header] = ImVec4(0.24f, 0.45f, 0.39f, 0.75f);
  c[ImGuiCol_HeaderHovered] = ImVec4(0.29f, 0.57f, 0.48f, 0.85f);
  c[ImGuiCol_HeaderActive] = ImVec4(0.31f, 0.65f, 0.53f, 1.0f);
  c[ImGuiCol_SliderGrab] = ImVec4(0.92f, 0.65f, 0.22f, 1.0f);
  c[ImGuiCol_SliderGrabActive] = ImVec4(1.0f, 0.77f, 0.34f, 1.0f);
  c[ImGuiCol_CheckMark] = ImVec4(0.35f, 0.78f, 0.61f, 1.0f);
  c[ImGuiCol_Separator] = ImVec4(0.22f, 0.23f, 0.24f, 1.0f);
  c[ImGuiCol_Text] = ImVec4(0.91f, 0.91f, 0.89f, 1.0f);
  c[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.52f, 0.52f, 1.0f);
}

void meter(const char *label, float value, const ImVec4 &color) {
  ImGui::TextDisabled("%s", label);
  ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);
  ImGui::ProgressBar(std::clamp(value, 0.0f, 1.0f), ImVec2(-1, 7), "");
  ImGui::PopStyleColor();
}

void normalizeRange(std::array<float, 2> &range, float absoluteMin, float absoluteMax) {
  range[0] = std::clamp(range[0], absoluteMin, absoluteMax - 0.01f);
  range[1] = std::clamp(range[1], range[0] + 0.01f, absoluteMax);
}

bool parameter(const char *label, float &value, float min, float max, const char *format) {
  ImGui::TextDisabled("%s", label);
  ImGui::SetNextItemWidth(-1);
  return ImGui::SliderFloat((std::string("##") + label).c_str(), &value, min, max, format);
}

void drawConnection(App &app) {
  ImGui::BeginChild("connection", ImVec2(250, 0), ImGuiChildFlags_Borders);
  ImGui::Text("AMP MODELLER");
  ImGui::TextDisabled("Teensy 4.1 / NAM A2 nano");
  ImGui::Separator();

  const bool online = app.serial.isOpen();
  ImGui::TextColored(online ? ImVec4(0.35f, 0.78f, 0.61f, 1) : ImVec4(0.95f, 0.42f, 0.36f, 1),
                     online ? "ONLINE" : "OFFLINE");
  ImGui::SameLine();
  if (ImGui::SmallButton("R")) app.refreshPorts();
  helpMarker("Refresh serial devices");

  const char *preview = app.ports.empty() ? "No Teensy found" : app.ports[app.selectedPort].c_str();
  ImGui::SetNextItemWidth(-1);
  if (ImGui::BeginCombo("##port", preview)) {
    for (int i = 0; i < static_cast<int>(app.ports.size()); ++i) {
      if (ImGui::Selectable(app.ports[i].c_str(), i == app.selectedPort)) app.selectedPort = i;
    }
    ImGui::EndCombo();
  }
  if (!online) {
    ImGui::BeginDisabled(app.ports.empty());
    if (ImGui::Button("Connect", ImVec2(-1, 0))) {
      std::string error;
      if (app.serial.open(app.ports[app.selectedPort], error)) {
        app.addLog("connected " + app.ports[app.selectedPort]);
        app.send("GET");
        app.send("LIST");
      } else app.addLog("! " + error);
    }
    ImGui::EndDisabled();
  } else if (ImGui::Button("Disconnect", ImVec2(-1, 0))) app.serial.close();

  ImGui::Spacing();
  ImGui::TextDisabled("MODEL");
  ImGui::TextWrapped("%s", app.state.modelName.c_str());
  ImGui::TextColored(app.state.modelReady ? ImVec4(0.35f, 0.78f, 0.61f, 1) : ImVec4(0.95f, 0.42f, 0.36f, 1),
                     app.state.modelReady ? "ready" : "not loaded");
  ImGui::TextWrapped("%s", app.state.message.c_str());
  ImGui::Spacing();
  meter("INPUT", app.state.inputPeak, ImVec4(0.35f, 0.78f, 0.61f, 1));
  meter("OUTPUT", app.state.outputPeak, ImVec4(0.92f, 0.65f, 0.22f, 1));
  ImGui::TextDisabled("CPU %.1f%%   PEAK %.1f%%", app.state.cpu, app.state.maxCpu);

  ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 82);
  ImGui::Separator();
  ImGui::TextDisabled("DEVICE LOG");
  if (ImGui::BeginChild("log", ImVec2(0, 48))) {
    const int first = std::max(0, static_cast<int>(app.log.size()) - 4);
    for (int i = first; i < static_cast<int>(app.log.size()); ++i) ImGui::TextUnformatted(app.log[i].c_str());
  }
  ImGui::EndChild();
  ImGui::EndChild();
}

void drawModels(App &app) {
  ImGui::TextDisabled("MODEL LIBRARY");
  if (ImGui::Button("Fender Deluxe", ImVec2(150, 0))) app.send("MODEL fender");
  ImGui::SameLine();
  if (ImGui::Button("Rectifier Red", ImVec2(150, 0))) app.send("MODEL rectifier");
  ImGui::SameLine();
  if (ImGui::Button("<", ImVec2(34, 0))) app.send("MODEL prev");
  helpMarker("Previous embedded model");
  ImGui::SameLine();
  if (ImGui::Button(">", ImVec2(34, 0))) app.send("MODEL next");
  helpMarker("Next embedded model");
  ImGui::SameLine();
  if (ImGui::Button("Refresh SD")) {
    app.sdModels.clear();
    app.send("LIST");
  }

  ImGui::SetNextItemWidth(330);
  ImGui::InputText("SD path", app.sdPath, sizeof(app.sdPath));
  ImGui::SameLine();
  if (ImGui::Button("Load")) app.send(std::string("LOAD ") + app.sdPath);
  if (!app.sdModels.empty()) {
    ImGui::SameLine();
    if (ImGui::BeginCombo("##sdmodels", "Choose SD model")) {
      for (const auto &path : app.sdModels) {
        if (ImGui::Selectable(path.c_str())) std::snprintf(app.sdPath, sizeof(app.sdPath), "%s", path.c_str());
      }
      ImGui::EndCombo();
    }
  }
}

void drawChain(App &app) {
  static const std::array<const char *, 7> blocks = {"gate", "lowcut", "drive", "amp", "cab", "presence", "output"};
  ImGui::TextDisabled("SIGNAL CHAIN");
  for (int i = 0; i < static_cast<int>(app.state.chain.size()); ++i) {
    ImGui::PushID(i);
    ImGui::Button(app.state.chain[i].c_str(), ImVec2(112, 34));
    ImGui::SameLine();
    ImGui::BeginDisabled(i == 0);
    if (ImGui::SmallButton("^")) std::swap(app.state.chain[i], app.state.chain[i - 1]);
    ImGui::EndDisabled();
    helpMarker("Move block earlier");
    ImGui::SameLine();
    ImGui::BeginDisabled(i + 1 == static_cast<int>(app.state.chain.size()));
    if (ImGui::SmallButton("v")) std::swap(app.state.chain[i], app.state.chain[i + 1]);
    ImGui::EndDisabled();
    helpMarker("Move block later");
    ImGui::SameLine();
    if (ImGui::SmallButton("x")) {
      app.state.chain.erase(app.state.chain.begin() + i);
      --i;
    }
    helpMarker("Remove block");
    ImGui::PopID();
  }
  ImGui::BeginDisabled(app.state.chain.size() >= 8);
  if (ImGui::BeginCombo("Add block", "Select")) {
    for (const char *block : blocks) {
      if (ImGui::Selectable(block)) app.state.chain.emplace_back(block);
    }
    ImGui::EndCombo();
  }
  ImGui::EndDisabled();
}

void drawEditor(App &app) {
  ImGui::SameLine();
  ImGui::BeginGroup();
  ImGui::BeginChild("editor", ImVec2(0, 0), ImGuiChildFlags_Borders);
  ImGui::Text("RIG EDITOR");
  ImGui::SameLine(ImGui::GetContentRegionAvail().x - 250);
  ImGui::Checkbox("Test tone", &app.state.testTone);
  ImGui::SameLine();
  ImGui::PushStyleColor(ImGuiCol_Button, app.state.bypass ? ImVec4(0.55f, 0.18f, 0.16f, 1) : ImVec4(0.18f, 0.48f, 0.37f, 1));
  if (ImGui::Button(app.state.bypass ? "BYPASSED" : "ACTIVE", ImVec2(100, 0))) {
    app.state.bypass = !app.state.bypass;
    app.send(std::string("SET bypass ") + (app.state.bypass ? "1" : "0"));
  }
  ImGui::PopStyleColor();
  ImGui::Separator();
  drawModels(app);
  ImGui::Separator();

  const float chainWidth = 205;
  ImGui::BeginChild("chain", ImVec2(chainWidth, -50));
  drawChain(app);
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginChild("params", ImVec2(0, -50));
  ImGui::TextDisabled("PARAMETERS");
  const float width = ImGui::GetContentRegionAvail().x;
  ImGui::BeginChild("leftparams", ImVec2(width * 0.5f - 6, 0));
  parameter("INPUT DRIVE", app.state.drive, app.state.driveRange[0], app.state.driveRange[1], "%.2fx");
  parameter("NOISE GATE", app.state.gate, -96.0f, -24.0f, "%.0f dB");
  parameter("LOW CUT", app.state.lowcut, 20.0f, 500.0f, "%.0f Hz");
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginChild("rightparams", ImVec2(0, 0));
  parameter("PRESENCE", app.state.presence, app.state.presenceRange[0], app.state.presenceRange[1], "%+.2f");
  parameter("CAB BLEND", app.state.cab, 0.0f, 1.0f, "%.0f%%");
  parameter("OUTPUT", app.state.output, app.state.outputRange[0], app.state.outputRange[1], "%.2fx");
  ImGui::EndChild();
  ImGui::EndChild();

  if (ImGui::CollapsingHeader("Physical knob ranges")) {
    ImGui::TextDisabled("These limits control the three expansion-board pots and the editor sliders.");
    ImGui::SetNextItemWidth(220); ImGui::DragFloat2("Drive", app.state.driveRange.data(), 0.01f, 0.0f, 4.0f, "%.2f");
    ImGui::SetNextItemWidth(220); ImGui::DragFloat2("Presence", app.state.presenceRange.data(), 0.01f, -1.0f, 1.0f, "%.2f");
    ImGui::SetNextItemWidth(220); ImGui::DragFloat2("Output", app.state.outputRange.data(), 0.01f, 0.0f, 1.5f, "%.2f");
    normalizeRange(app.state.driveRange, 0.0f, 4.0f);
    normalizeRange(app.state.presenceRange, -1.0f, 1.0f);
    normalizeRange(app.state.outputRange, 0.0f, 1.5f);
  }

  ImGui::Separator();
  if (ImGui::Button("Apply rig", ImVec2(130, 0))) for (const auto &command : patchCommands(app.state)) app.send(command);
  ImGui::SameLine();
  if (ImGui::Button("Read device", ImVec2(130, 0))) app.send("GET");
  ImGui::SameLine();
  if (ImGui::Button("Clean")) {
    app.state.drive = 0.75f; app.state.output = 0.9f; app.state.gate = -82; app.state.lowcut = 75; app.state.presence = 0.05f;
  }
  ImGui::SameLine();
  if (ImGui::Button("Crunch")) {
    app.state.drive = 1.35f; app.state.output = 0.75f; app.state.gate = -72; app.state.lowcut = 90; app.state.presence = 0.18f;
  }
  ImGui::SameLine();
  if (ImGui::Button("Lead")) {
    app.state.drive = 2.15f; app.state.output = 0.62f; app.state.gate = -64; app.state.lowcut = 105; app.state.presence = 0.28f;
  }
  ImGui::EndChild();
  ImGui::EndGroup();
}
}

int main(int, char **) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return 1;
  SDL_Window *window = SDL_CreateWindow("Amp Modeller", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
      1180, 760, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
  if (!window) return 1;
  SDL_GLContext context = SDL_GL_CreateContext(window);
  SDL_GL_SetSwapInterval(1);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::GetIO().IniFilename = nullptr;
  setStyle();
  ImGui_ImplSDL2_InitForOpenGL(window, context);
  ImGui_ImplOpenGL2_Init();
  App app;
  app.refreshPorts();

  bool running = true;
  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL2_ProcessEvent(&event);
      if (event.type == SDL_QUIT) running = false;
      if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE &&
          event.window.windowID == SDL_GetWindowID(window)) running = false;
    }
    app.poll();
    if (!app.serial.isOpen() && std::chrono::steady_clock::now() - app.lastRefresh > std::chrono::seconds(2)) app.refreshPorts();

    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    const ImGuiViewport *viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::Begin("Amp Modeller", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    drawConnection(app);
    drawEditor(app);
    ImGui::End();

    ImGui::Render();
    int width = 0, height = 0;
    SDL_GL_GetDrawableSize(window, &width, &height);
    glViewport(0, 0, width, height);
    glClearColor(0.055f, 0.061f, 0.066f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(window);
  }

  ImGui_ImplOpenGL2_Shutdown();
  ImGui_ImplSDL2_Shutdown();
  ImGui::DestroyContext();
  SDL_GL_DeleteContext(context);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
