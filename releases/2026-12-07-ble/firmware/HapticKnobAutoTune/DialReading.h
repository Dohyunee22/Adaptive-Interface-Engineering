#pragma once

#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>

namespace dial {

constexpr double tau = 6.2831853071795864769;

enum class Status : uint8_t {
  live, fault, calibrating, tuning, starting, idle, switching, sensorWait,
  recovering, coast, badProfile
};

inline const char* statusText(Status s) {
  switch (s) {
    case Status::live: return "LIVE";
    case Status::fault: return "FAULT";
    case Status::calibrating: return "CALIBRATING";
    case Status::tuning: return "AUTO TUNING";
    case Status::starting: return "STARTING";
    case Status::idle: return "IDLE";
    case Status::switching: return "SWITCHING";
    case Status::sensorWait: return "SENSOR WAIT";
    case Status::recovering: return "RECOVERING";
    case Status::coast: return "COAST";
    default: return "PROFILE ERROR";
  }
}

struct Reading {
  Status status = Status::idle;
  uint8_t mode = 1;
  uint16_t frame = 0;
  char text[16] = {};
};

inline uint16_t graphicFrame(double ratio, unsigned count) {
  ratio = ratio < 0 ? 0 : (ratio > 1 ? 1 : ratio);
  return static_cast<uint16_t>(std::lround(ratio * (count - 1)));
}

inline int ordinal(int index, int count) {
  const int mod = index % count;
  return mod < 0 ? mod + count : mod;
}

template <size_t N> inline void signedValue(char (&out)[N], double x) {
  const double rounded = std::round(x);
  if (rounded > 9999 || rounded < -9999) {
    std::snprintf(out, N, "%sHI", rounded < 0 ? "-" : "+");
  } else if (rounded == 0) {
    std::snprintf(out, N, "0");
  } else {
    std::snprintf(out, N, "%+d", int(rounded));
  }
}

template <class Snapshot> inline Status stateOf(const Snapshot& f) {
  if (f.state == 3) return Status::fault;
  if (f.state == 1) return Status::calibrating;
  if (f.state == 4) return Status::tuning;
  if (f.waiting) return Status::starting;
  if (f.state == 0) return Status::idle;
  if (f.pending) return Status::switching;
  if (!f.valid || !std::isfinite(f.angle) || !std::isfinite(f.vel)) return Status::sensorWait;
  if (f.coast) return Status::recovering;
  if (f.state != 2 || f.mode < 1 || f.mode > 16) return Status::badProfile;

  if (!f.enabled && f.mode != 1) return Status::coast;
  return Status::live;
}

template <class Snapshot> inline Reading toReading(const Snapshot& f, uint16_t frameCount) {
  Reading r;
  r.status = stateOf(f);
  r.mode = f.mode >= 1 && f.mode <= 16 ? static_cast<uint8_t>(f.mode) : 0;
  if (r.status != Status::live) return r;
  if (!frameCount || f.p.steps < 2 || f.p.steps > 99 || f.p.half <= 0 || f.p.half > 180) {
    r.status = Status::badProfile;
    return r;
  }
  const int steps = f.p.steps;
  const int bin = ordinal(f.bin, steps);
  const double turns = double(f.angle) / tau;
  const double degrees = turns * 360.;
  const double phase = turns - std::floor(turns);
  double ratio = phase;
  switch (f.mode) {
    case 1: case 14: {
      double wrapped = std::remainder(std::round(degrees), 360.);
      if (std::fabs(wrapped) == 180.) wrapped = std::copysign(180., degrees);
      signedValue(r.text, wrapped);
      break;
    }
    case 2: case 3: case 4: case 5: case 13:
      std::snprintf(r.text, sizeof(r.text), "%02d", bin + 1);
      break;
    case 6: case 16: {
      const int pos = f.mode == 6 ? (f.bin < 0 ? 0 : (f.bin >= steps ? steps - 1 : f.bin)) : bin;
      std::snprintf(r.text, sizeof(r.text), "%02d/%02d", pos + 1, steps);
      ratio = double(pos) / (steps - 1);
      break;
    }
    case 7: case 8: case 9: {
      const double half = f.mode == 9 ? 180. : f.p.half;
      signedValue(r.text, degrees);
      ratio = .5 + degrees / (2. * half);
      break;
    }
    case 10:
      std::snprintf(r.text, sizeof(r.text), "%s", f.bin == 0 ? "A" : "B");
      ratio = f.bin == 0 ? 0. : 1.;
      break;
    case 11: case 12: {
      const double rpm = double(f.vel) * 60. / tau;
      signedValue(r.text, rpm);
      ratio = .5 + rpm / 240.;
      break;
    }
    case 15:
      std::snprintf(r.text, sizeof(r.text), "%s", f.event ? "ON" : "OFF");
      ratio = f.event ? 1. : 0.;
      break;
  }
  r.frame = graphicFrame(ratio, frameCount);
  return r;
}
}
