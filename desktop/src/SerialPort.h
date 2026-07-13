#pragma once

#include <string>
#include <vector>

class SerialPort {
public:
  ~SerialPort();
  SerialPort(const SerialPort &) = delete;
  SerialPort &operator=(const SerialPort &) = delete;
  SerialPort() = default;

  bool open(const std::string &path, std::string &error);
  void close();
  bool isOpen() const { return fd_ >= 0; }
  bool writeLine(const std::string &line, std::string &error);
  std::vector<std::string> readLines(std::string &error);
  static std::vector<std::string> availablePorts();

private:
  int fd_ = -1;
  std::string receiveBuffer_;
};
