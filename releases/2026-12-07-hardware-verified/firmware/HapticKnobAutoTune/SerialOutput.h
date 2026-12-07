#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#if defined(ARDUINO_ARCH_ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif

namespace hk {



struct OutputLock {
#if defined(ARDUINO_ARCH_ESP32)
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  void enter() { portENTER_CRITICAL(&mux); }
  void leave() { portEXIT_CRITICAL(&mux); }
#else
  void enter() {}
  void leave() {}
#endif
};
struct OutputGuard {
  OutputLock& lock;
  explicit OutputGuard(OutputLock& value) : lock(value) { lock.enter(); }
  ~OutputGuard() { lock.leave(); }
};




class SerialOutput {
 public:
  static constexpr size_t lineSize = 192;

  bool enqueue(const char* text, bool trace = false) {
    const size_t bytes = std::strlen(text) + 1;
    const size_t reserve = trace ? 192 : 0;
    OutputGuard guard(lock_);
    if (bytes >= lineSize || bytes + reserve > sizeof(replies_) - queued_) return false;
    for (size_t i = 0; i < bytes; ++i) {
      replies_[tail_] = i + 1 == bytes ? '\n' : text[i];
      tail_ = (tail_ + 1) % sizeof(replies_);
    }
    queued_ += bytes;
    return true;
  }



  bool enqueuePacket(const char* bytes, size_t size) {
    if (!size || bytes[size-1]!='\n') return false;
    size_t lineBytes=0;
    for (size_t i=0; i<size; ++i) {
      if (++lineBytes>=lineSize) return false;
      if (bytes[i]=='\n') lineBytes=0;
    }
    OutputGuard guard(lock_);
    if (size+256 > sizeof(replies_)-queued_) return false;
    for (size_t i=0; i<size; ++i) {
      replies_[tail_]=bytes[i];
      tail_=(tail_+1)%sizeof(replies_);
    }
    queued_+=size;
    return true;
  }
  void setRaw(const char* text, size_t length) { OutputGuard guard(lock_); copyLine(raw_, rawLen_, text, length); }


  void setLive(const char* text, size_t length) { OutputGuard guard(lock_); copyLine(live_, liveLen_, text, length); }
  void setDetail(const char* text, size_t length) { OutputGuard guard(lock_); copyLine(detail_, detailLen_, text, length); }
  bool detailPending() { OutputGuard guard(lock_); return detailLen_ != 0; }

  template <typename Port>
  void pump(Port& port) {
    size_t budget = 128;
    for (int calls = 0; calls < 4 && budget; ++calls) {
      const int available = port.availableForWrite();
      if (available <= 0) return;
      if (sent_ == activeLen_ && !nextLine()) return;
      size_t n = activeLen_ - sent_;
      if (n > size_t(available)) n = size_t(available);
      if (n > budget) n = budget;
      const size_t written = port.write(reinterpret_cast<const uint8_t*>(active_ + sent_), n);
      if (written > n) return;
      sent_ += written;
      budget -= written;
      if (written < n) return;
    }
  }

 private:
  OutputLock lock_;
  char raw_[lineSize]{};
  size_t rawLen_=0;
  char replies_[1536]{}, active_[lineSize]{}, live_[lineSize]{}, detail_[lineSize]{};
  size_t head_ = 0, tail_ = 0, queued_ = 0, activeLen_ = 0, sent_ = 0;
  size_t liveLen_ = 0, detailLen_ = 0;

  static void copyLine(char* target, size_t& count, const char* text, size_t bytes) {
    if (!bytes || bytes + 1 > lineSize) return;
    std::memcpy(target, text, bytes);
    target[bytes] = '\n';
    count = bytes + 1;
  }

  bool nextLine() {
    OutputGuard guard(lock_);
    sent_ = 0;
    activeLen_ = 0;
    if (queued_) {
      do {
        active_[activeLen_++] = replies_[head_];
        head_ = (head_ + 1) % sizeof(replies_);
        --queued_;
      } while (active_[activeLen_ - 1] != '\n');
    } else if (liveLen_) {
      activeLen_ = liveLen_;
      std::memcpy(active_, live_, liveLen_);
      liveLen_ = 0;
    } else if (rawLen_) {
      activeLen_ = rawLen_;
      std::memcpy(active_, raw_, rawLen_);
      rawLen_ = 0;
    } else if (detailLen_) {
      activeLen_ = detailLen_;
      std::memcpy(active_, detail_, detailLen_);
      detailLen_ = 0;
    }
    return activeLen_ != 0;
  }
};
}
