#include "SerialPort.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

SerialPort::~SerialPort() { close(); }

bool SerialPort::open(const std::string &path, std::string &error) {
  close();
  fd_ = ::open(path.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
  if (fd_ < 0) {
    error = std::strerror(errno);
    return false;
  }
  termios options{};
  if (tcgetattr(fd_, &options) != 0) {
    error = std::strerror(errno);
    close();
    return false;
  }
  cfmakeraw(&options);
  cfsetispeed(&options, B115200);
  cfsetospeed(&options, B115200);
  options.c_cflag |= CLOCAL | CREAD;
  options.c_cflag &= ~CRTSCTS;
  if (tcsetattr(fd_, TCSANOW, &options) != 0) {
    error = std::strerror(errno);
    close();
    return false;
  }
  tcflush(fd_, TCIOFLUSH);
  return true;
}

void SerialPort::close() {
  if (fd_ >= 0) ::close(fd_);
  fd_ = -1;
  receiveBuffer_.clear();
}

bool SerialPort::writeLine(const std::string &line, std::string &error) {
  if (fd_ < 0) {
    error = "serial port is closed";
    return false;
  }
  const std::string payload = line + "\n";
  const ssize_t count = ::write(fd_, payload.data(), payload.size());
  if (count != static_cast<ssize_t>(payload.size())) {
    error = count < 0 ? std::strerror(errno) : "short serial write";
    return false;
  }
  return true;
}

std::vector<std::string> SerialPort::readLines(std::string &error) {
  std::vector<std::string> lines;
  if (fd_ < 0) return lines;
  char buffer[512];
  for (;;) {
    const ssize_t count = ::read(fd_, buffer, sizeof(buffer));
    if (count > 0) receiveBuffer_.append(buffer, static_cast<size_t>(count));
    else if (count < 0 && errno != EAGAIN && errno != EWOULDBLOCK) error = std::strerror(errno);
    if (count <= 0 || count < static_cast<ssize_t>(sizeof(buffer))) break;
  }
  size_t newline = 0;
  while ((newline = receiveBuffer_.find('\n')) != std::string::npos) {
    std::string line = receiveBuffer_.substr(0, newline);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    receiveBuffer_.erase(0, newline + 1);
    if (!line.empty()) lines.push_back(std::move(line));
  }
  if (receiveBuffer_.size() > 8192) receiveBuffer_.clear();
  return lines;
}

std::vector<std::string> SerialPort::availablePorts() {
  std::vector<std::string> ports;
  std::error_code error;
  for (const auto &entry : std::filesystem::directory_iterator("/dev", error)) {
    const std::string name = entry.path().filename().string();
    if (name.rfind("cu.usbmodem", 0) == 0 || name.rfind("ttyACM", 0) == 0 ||
        name.rfind("ttyUSB", 0) == 0) ports.push_back(entry.path().string());
  }
  std::sort(ports.begin(), ports.end());
  return ports;
}
