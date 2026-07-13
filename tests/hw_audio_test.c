#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

typedef struct {
  int have_state;
  float drive;
  float output;
  float gate;
  float lowcut;
  float presence;
  float cab;
  int test;
  int bypass;
  int model;
  int model_index;
  float input_peak;
  float output_peak;
  float cpu;
  float max_cpu;
  char chain[160];
  char model_name[96];
  char drive_range[32];
  char msg[160];
} State;

typedef struct {
  double rms;
  double peak;
  double dbfs;
  double estimated_hz;
  double duration_s;
  long frames;
  int channels;
  int sample_rate;
} WavStats;

static long now_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

static void sleep_ms(int ms) {
  struct timespec ts;
  ts.tv_sec = ms / 1000;
  ts.tv_nsec = (long)(ms % 1000) * 1000000L;
  nanosleep(&ts, NULL);
}

static int starts_with(const char *s, const char *prefix) {
  return strncmp(s, prefix, strlen(prefix)) == 0;
}

static const char *find_key(const char *line, const char *key) {
  char pattern[32];
  snprintf(pattern, sizeof(pattern), "%s=", key);
  const char *p = line;
  while ((p = strstr(p, pattern)) != NULL) {
    if (p == line || p[-1] == ' ') return p + strlen(pattern);
    ++p;
  }
  return NULL;
}

static float parse_float_key(const char *line, const char *key, float fallback) {
  const char *p = find_key(line, key);
  if (!p) return fallback;
  return strtof(p, NULL);
}

static int parse_int_key(const char *line, const char *key, int fallback) {
  const char *p = find_key(line, key);
  if (!p) return fallback;
  return (int)strtol(p, NULL, 10);
}

static void parse_string_key(const char *line, const char *key, char *out, size_t out_size) {
  const char *p = find_key(line, key);
  if (!p || out_size == 0) return;
  size_t i = 0;
  while (p[i] && !isspace((unsigned char)p[i]) && i + 1 < out_size) {
    out[i] = p[i];
    ++i;
  }
  out[i] = '\0';
}

static int parse_state_line(const char *line, State *state) {
  if (!starts_with(line, "STATE ")) return 0;
  state->have_state = 1;
  state->drive = parse_float_key(line, "drive", state->drive);
  state->output = parse_float_key(line, "output", state->output);
  state->gate = parse_float_key(line, "gate", state->gate);
  state->lowcut = parse_float_key(line, "lowcut", state->lowcut);
  state->presence = parse_float_key(line, "presence", state->presence);
  state->cab = parse_float_key(line, "cab", state->cab);
  state->test = parse_int_key(line, "test", state->test);
  state->bypass = parse_int_key(line, "bypass", state->bypass);
  state->model = parse_int_key(line, "model", state->model);
  state->model_index = parse_int_key(line, "modelIndex", state->model_index);
  state->input_peak = parse_float_key(line, "in", state->input_peak);
  state->output_peak = parse_float_key(line, "out", state->output_peak);
  state->cpu = parse_float_key(line, "cpu", state->cpu);
  state->max_cpu = parse_float_key(line, "max", state->max_cpu);
  parse_string_key(line, "chain", state->chain, sizeof(state->chain));
  parse_string_key(line, "modelName", state->model_name, sizeof(state->model_name));
  parse_string_key(line, "driveRange", state->drive_range, sizeof(state->drive_range));
  parse_string_key(line, "msg", state->msg, sizeof(state->msg));
  return 1;
}

static int open_serial(const char *path) {
  int fd = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK);
  if (fd < 0) {
    fprintf(stderr, "FAIL serial_open path=%s error=%s\n", path, strerror(errno));
    return -1;
  }

  struct termios tio;
  memset(&tio, 0, sizeof(tio));
  if (tcgetattr(fd, &tio) != 0) {
    fprintf(stderr, "FAIL serial_attr error=%s\n", strerror(errno));
    close(fd);
    return -1;
  }

  cfmakeraw(&tio);
  cfsetspeed(&tio, B115200);
  tio.c_cflag |= CLOCAL | CREAD;
  tio.c_cflag &= ~CRTSCTS;
  tio.c_cc[VMIN] = 0;
  tio.c_cc[VTIME] = 1;

  if (tcsetattr(fd, TCSANOW, &tio) != 0) {
    fprintf(stderr, "FAIL serial_setattr error=%s\n", strerror(errno));
    close(fd);
    return -1;
  }

  tcflush(fd, TCIOFLUSH);
  return fd;
}

static int send_line(int fd, const char *line) {
  char buf[256];
  snprintf(buf, sizeof(buf), "%s\n", line);
  size_t len = strlen(buf);
  ssize_t written = write(fd, buf, len);
  if (written != (ssize_t)len) {
    fprintf(stderr, "FAIL serial_write command=\"%s\" error=%s\n", line, strerror(errno));
    return 0;
  }
  printf("> %s\n", line);
  return 1;
}

static int wait_for_state(int fd, int timeout_ms, State *state) {
  char read_buf[256];
  char line[512];
  size_t line_len = 0;
  long deadline = now_ms() + timeout_ms;

  while (now_ms() < deadline) {
    ssize_t n = read(fd, read_buf, sizeof(read_buf));
    if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
      fprintf(stderr, "FAIL serial_read error=%s\n", strerror(errno));
      return 0;
    }
    if (n <= 0) {
      sleep_ms(10);
      continue;
    }
    for (ssize_t i = 0; i < n; ++i) {
      char c = read_buf[i];
      if (c == '\r') continue;
      if (c == '\n') {
        line[line_len] = '\0';
        if (line_len > 0) {
          printf("< %s\n", line);
          if (parse_state_line(line, state)) return 1;
        }
        line_len = 0;
      } else if (line_len + 1 < sizeof(line)) {
        line[line_len++] = c;
      }
    }
  }

  fprintf(stderr, "FAIL state_timeout timeout_ms=%d\n", timeout_ms);
  return 0;
}

static int wait_for_prefix(int fd, const char *prefix, int timeout_ms, char *out, size_t out_size) {
  char read_buf[256];
  char line[512];
  size_t line_len = 0;
  long deadline = now_ms() + timeout_ms;

  while (now_ms() < deadline) {
    ssize_t n = read(fd, read_buf, sizeof(read_buf));
    if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) return 0;
    if (n <= 0) {
      sleep_ms(10);
      continue;
    }
    for (ssize_t i = 0; i < n; ++i) {
      const char c = read_buf[i];
      if (c == '\r') continue;
      if (c == '\n') {
        line[line_len] = '\0';
        if (starts_with(line, prefix)) {
          snprintf(out, out_size, "%s", line);
          return 1;
        }
        line_len = 0;
      } else if (line_len + 1 < sizeof(line)) {
        line[line_len++] = c;
      }
    }
  }
  return 0;
}

static int wait_for_output_peak(int fd, float threshold, int timeout_ms, State *state) {
  long deadline = now_ms() + timeout_ms;
  while (now_ms() < deadline) {
    if (!send_line(fd, "GET")) return 0;
    if (!wait_for_state(fd, 1200, state)) return 0;
    if (state->output_peak >= threshold) return 1;
    sleep_ms(150);
  }
  fprintf(stderr, "FAIL output_meter threshold=%.3f last=%.3f\n", threshold, state->output_peak);
  return 0;
}

static int wait_for_chain(int fd, const char *expected, int timeout_ms, State *state) {
  long deadline = now_ms() + timeout_ms;
  while (now_ms() < deadline) {
    if (!wait_for_state(fd, 1200, state)) return 0;
    if (strcmp(state->chain, expected) == 0) return 1;
  }
  fprintf(stderr, "FAIL chain_timeout expected=%s actual=%s\n", expected, state->chain);
  return 0;
}

static int wait_for_model(int fd, int expected_index, const char *expected_name, int timeout_ms, State *state) {
  long deadline = now_ms() + timeout_ms;
  while (now_ms() < deadline) {
    if (!wait_for_state(fd, 1200, state)) return 0;
    if (state->model && state->model_index == expected_index && strcmp(state->model_name, expected_name) == 0) return 1;
  }
  fprintf(stderr, "FAIL model_timeout expected=%s actual=%s index=%d\n",
          expected_name, state->model_name, state->model_index);
  return 0;
}

static int wait_for_drive_range(int fd, const char *expected, int timeout_ms, State *state) {
  long deadline = now_ms() + timeout_ms;
  while (now_ms() < deadline) {
    if (!wait_for_state(fd, 1200, state)) return 0;
    if (strcmp(state->drive_range, expected) == 0) return 1;
  }
  fprintf(stderr, "FAIL range_timeout expected=%s actual=%s\n", expected, state->drive_range);
  return 0;
}

static uint16_t rd16(const unsigned char *p) {
  return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd32(const unsigned char *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int read_wav_stats(const char *path, WavStats *stats) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    fprintf(stderr, "FAIL wav_open path=%s error=%s\n", path, strerror(errno));
    return 0;
  }

  unsigned char hdr[12];
  if (fread(hdr, 1, sizeof(hdr), f) != sizeof(hdr) || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) {
    fprintf(stderr, "FAIL wav_header path=%s\n", path);
    fclose(f);
    return 0;
  }

  int audio_format = 0;
  int channels = 0;
  int sample_rate = 0;
  int bits = 0;
  long data_pos = -1;
  uint32_t data_size = 0;

  for (;;) {
    unsigned char chunk[8];
    if (fread(chunk, 1, sizeof(chunk), f) != sizeof(chunk)) break;
    uint32_t size = rd32(chunk + 4);
    long payload = ftell(f);
    if (memcmp(chunk, "fmt ", 4) == 0) {
      unsigned char fmt[32];
      size_t want = size < sizeof(fmt) ? size : sizeof(fmt);
      if (fread(fmt, 1, want, f) != want) break;
      audio_format = rd16(fmt);
      channels = rd16(fmt + 2);
      sample_rate = (int)rd32(fmt + 4);
      bits = rd16(fmt + 14);
    } else if (memcmp(chunk, "data", 4) == 0) {
      data_pos = payload;
      data_size = size;
      break;
    }
    fseek(f, payload + size + (size & 1), SEEK_SET);
  }

  if (data_pos < 0 || channels <= 0 || sample_rate <= 0) {
    fprintf(stderr, "FAIL wav_chunks path=%s\n", path);
    fclose(f);
    return 0;
  }

  if (!((audio_format == 1 && (bits == 16 || bits == 24 || bits == 32)) || (audio_format == 3 && bits == 32))) {
    fprintf(stderr, "FAIL wav_format format=%d bits=%d supported=pcm16,pcm24,pcm32,float32\n", audio_format, bits);
    fclose(f);
    return 0;
  }

  fseek(f, data_pos, SEEK_SET);
  const int bytes_per_sample = bits / 8;
  const int frame_bytes = bytes_per_sample * channels;
  long frames = data_size / frame_bytes;
  double sum_sq = 0.0;
  double peak = 0.0;
  long zero_crossings = 0;
  int last_sign = 0;

  for (long frame = 0; frame < frames; ++frame) {
    double mono = 0.0;
    for (int ch = 0; ch < channels; ++ch) {
      unsigned char b[4] = {0, 0, 0, 0};
      if (fread(b, 1, bytes_per_sample, f) != (size_t)bytes_per_sample) {
        fclose(f);
        return 0;
      }
      double x = 0.0;
      if (audio_format == 3 && bits == 32) {
        float xf;
        memcpy(&xf, b, sizeof(xf));
        x = xf;
      } else if (bits == 16) {
        x = (int16_t)rd16(b) / 32768.0;
      } else if (bits == 24) {
        int32_t v = (int32_t)b[0] | ((int32_t)b[1] << 8) | ((int32_t)b[2] << 16);
        if (v & 0x800000) v |= ~0xffffff;
        x = v / 8388608.0;
      } else if (bits == 32) {
        int32_t v = (int32_t)rd32(b);
        x = v / 2147483648.0;
      }
      mono += x;
    }
    mono /= channels;
    sum_sq += mono * mono;
    if (fabs(mono) > peak) peak = fabs(mono);
    int sign = mono > 0.0 ? 1 : (mono < 0.0 ? -1 : 0);
    if (sign != 0 && last_sign != 0 && sign != last_sign) zero_crossings++;
    if (sign != 0) last_sign = sign;
  }

  fclose(f);
  stats->rms = frames > 0 ? sqrt(sum_sq / frames) : 0.0;
  stats->peak = peak;
  stats->dbfs = stats->rms > 0.0 ? 20.0 * log10(stats->rms) : -200.0;
  stats->estimated_hz = frames > 0 ? (zero_crossings * 0.5 * sample_rate) / frames : 0.0;
  stats->duration_s = sample_rate > 0 ? (double)frames / sample_rate : 0.0;
  stats->frames = frames;
  stats->channels = channels;
  stats->sample_rate = sample_rate;
  return 1;
}

static const char *arg_value(int argc, char **argv, const char *name) {
  for (int i = 1; i + 1 < argc; ++i) {
    if (strcmp(argv[i], name) == 0) return argv[i + 1];
  }
  return NULL;
}

static int has_arg(int argc, char **argv, const char *name) {
  for (int i = 1; i < argc; ++i) {
    if (strcmp(argv[i], name) == 0) return 1;
  }
  return 0;
}

static void usage(const char *argv0) {
  fprintf(stderr,
          "Usage: %s --serial /dev/cu.usbmodemXXXX [--wav capture.wav]\n"
          "       %s --wav capture.wav --no-serial\n",
          argv0, argv0);
}

int main(int argc, char **argv) {
  const char *serial_path = arg_value(argc, argv, "--serial");
  const char *wav_path = arg_value(argc, argv, "--wav");
  const int no_serial = has_arg(argc, argv, "--no-serial");

  if ((!serial_path && !no_serial) || (!serial_path && !wav_path)) {
    usage(argv[0]);
    return 2;
  }

  State state;
  memset(&state, 0, sizeof(state));
  state.gate = -70.0f;
  state.output = 0.8f;

  if (!no_serial) {
    int fd = open_serial(serial_path);
    if (fd < 0) return 1;

    sleep_ms(800);
    if (!send_line(fd, "GET") || !wait_for_state(fd, 3000, &state)) {
      close(fd);
      return 1;
    }
    printf("PASS serial_state chain=%s out=%.3f in=%.3f cpu=%.1f\n", state.chain, state.output_peak, state.input_peak, state.cpu);

    char models_line[256] = {0};
    if (!send_line(fd, "LIST") || !wait_for_prefix(fd, "MODELS ", 3000, models_line, sizeof(models_line))) {
      fprintf(stderr, "FAIL sd_list_response\n");
      close(fd);
      return 1;
    }
    printf("PASS sd_list %s\n", models_line);

    if (!send_line(fd, "CHAIN gate lowcut drive amp cab presence output") ||
        !wait_for_chain(fd, "gate,lowcut,drive,amp,cab,presence,output", 3000, &state)) {
      fprintf(stderr, "FAIL chain_apply chain=%s\n", state.chain);
      close(fd);
      return 1;
    }
    printf("PASS chain_apply chain=%s\n", state.chain);

    if (!send_line(fd, "RANGE drive 0.500 2.000") ||
        !wait_for_drive_range(fd, "0.500:2.000", 3000, &state) ||
        !send_line(fd, "RANGE drive 0.350 3.000") ||
        !wait_for_drive_range(fd, "0.350:3.000", 3000, &state)) {
      close(fd);
      return 1;
    }
    printf("PASS range_apply drive=%s\n", state.drive_range);

    if (!send_line(fd, "MODEL rectifier") ||
        !wait_for_model(fd, 1, "rectifier_red_ts9", 5000, &state)) {
      close(fd);
      return 1;
    }
    printf("PASS model_switch name=%s cpu=%.1f\n", state.model_name, state.cpu);
    if (!send_line(fd, "MODEL fender") ||
        !wait_for_model(fd, 0, "fender_deluxe_klon", 5000, &state)) {
      close(fd);
      return 1;
    }

    if (!send_line(fd, "SET bypass 0") || !wait_for_state(fd, 2000, &state) ||
        !send_line(fd, "SET output 0.800") || !wait_for_state(fd, 2000, &state) ||
        !send_line(fd, "SET test 1") || !wait_for_state(fd, 2000, &state)) {
      close(fd);
      return 1;
    }

    // The physical output pot may override the serial value after boot; 0.015 is
    // still comfortably above the processor's observed idle meter floor.
    if (!wait_for_output_peak(fd, 0.015f, 4000, &state)) {
      send_line(fd, "SET test 0");
      close(fd);
      return 1;
    }
    printf("PASS firmware_test_tone_meter out=%.3f in=%.3f\n", state.output_peak, state.input_peak);

    if (!wav_path) {
      send_line(fd, "SET test 0");
      wait_for_state(fd, 1000, &state);
    }
    close(fd);
  }

  if (wav_path) {
    WavStats stats;
    memset(&stats, 0, sizeof(stats));
    if (!read_wav_stats(wav_path, &stats)) return 1;
    printf("AUDIO file=%s sample_rate=%d channels=%d duration=%.2fs rms=%.6f dbfs=%.1f peak=%.6f est_hz=%.1f\n",
           wav_path, stats.sample_rate, stats.channels, stats.duration_s, stats.rms, stats.dbfs, stats.peak, stats.estimated_hz);
    if (stats.rms < 0.002 || stats.peak < 0.010) {
      fprintf(stderr, "FAIL captured_audio_too_quiet rms=%.6f peak=%.6f\n", stats.rms, stats.peak);
      return 1;
    }
    if (stats.estimated_hz < 350.0 || stats.estimated_hz > 550.0) {
      fprintf(stderr, "FAIL captured_audio_not_440hz estimated_hz=%.1f\n", stats.estimated_hz);
      return 1;
    }
    printf("PASS captured_audio tone_detected=1\n");
  }

  printf("PASS hw_audio_test\n");
  return 0;
}
