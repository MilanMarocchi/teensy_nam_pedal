#!/usr/bin/env sh
set -eu

serial=${SERIAL_PORT:-}
audio_device=${AUDIO_DEVICE_INDEX:-":0"}
audio_channel=${AUDIO_CHANNEL:-c0}
duration=${DURATION:-4}
capture=${CAPTURE_WAV:-build/tests/pedal_capture.wav}

if [ -z "$serial" ]; then
  serial=$(ls /dev/cu.usbmodem* 2>/dev/null | head -n 1 || true)
fi

if [ -z "$serial" ]; then
  echo "No Teensy serial port found. Set SERIAL_PORT=/dev/cu.usbmodemXXXX." >&2
  exit 1
fi

mkdir -p build/tests
./tools/build_hw_tests.sh

echo "Using serial port: $serial"
echo "Using ffmpeg avfoundation audio device: $audio_device"
echo "Using interface channel: $audio_channel"
echo "Tip: list devices with: ffmpeg -f avfoundation -list_devices true -i \"\""

build/tests/hw_audio_test --serial "$serial"

echo "Starting firmware test tone for capture..."
python3 - "$serial" <<'PY'
import sys, time
path = sys.argv[1]
with open(path, "wb", buffering=0) as f:
    time.sleep(0.2)
    f.write(b"SET bypass 0\n")
    f.write(b"SET output 0.800\n")
    f.write(b"SET test 1\n")
PY

if ! ffmpeg -hide_banner -loglevel warning -y \
  -f avfoundation -i "$audio_device" \
  -t "$duration" -af "pan=mono|c0=$audio_channel" -ar 44100 -sample_fmt s16 "$capture"; then
  python3 - "$serial" <<'PY'
import sys, time
path = sys.argv[1]
with open(path, "wb", buffering=0) as f:
    time.sleep(0.2)
    f.write(b"SET test 0\n")
PY
  exit 1
fi

echo "Stopping firmware test tone..."
python3 - "$serial" <<'PY'
import sys, time
path = sys.argv[1]
with open(path, "wb", buffering=0) as f:
    time.sleep(0.2)
    f.write(b"SET test 0\n")
PY

build/tests/hw_audio_test --wav "$capture" --no-serial
