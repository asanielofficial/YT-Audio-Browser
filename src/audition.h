#pragma once

// Audition: plays a short preview clip through the plugin's audio output.
// The GUI thread loads a clip; the audio thread only reads it (no locks, no allocation).

#include "pathstr.h"

#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace ytb {

class Audition {
 public:
   void setSampleRate(double sr) { rate_.store(sr > 0 ? sr : 44100.0); }
   double sampleRate() const { return rate_.load(); }

   // GUI thread. Reads a WAV (16/24-bit PCM or 32-bit float), resamples it to the host rate,
   // fades the ends and starts playing it. Deletes nothing.
   bool play(const PathStr &wavFile, std::string &err);
   void stop() { playing_.store(false, std::memory_order_release); }
   bool playing() const { return playing_.load(std::memory_order_acquire); }
   double seconds() const; // length of the loaded clip

   // Audio thread. When a preview is playing, overwrites `out` with it and returns true;
   // otherwise leaves `out` alone and returns false (the caller passes the input through).
   bool render(float *const *out, uint32_t channels, uint32_t frames);

 private:
   struct Clip {
      std::vector<float> l, r;
   };
   std::atomic<double> rate_{44100.0};
   std::atomic<const Clip *> cur_{nullptr};
   std::atomic<uint64_t> pos_{0};
   std::atomic<bool> playing_{false};
   std::mutex mu_;                           // GUI thread only
   std::deque<std::unique_ptr<Clip>> keep_; // recent clips stay alive so the audio thread never reads freed memory
};

// Reads a WAV into planar float, resampled to `rate`. Exposed for tests.
bool loadWav(const PathStr &file, double rate, std::vector<float> &l, std::vector<float> &r, std::string &err);

} // namespace ytb
