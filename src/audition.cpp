#include "audition.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>

namespace ytb {

namespace {
uint32_t le32(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
uint16_t le16(const unsigned char *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
} // namespace

bool loadWav(const PathStr &file, double rate, std::vector<float> &L, std::vector<float> &R, std::string &err) {
   std::ifstream in(std::filesystem::path(file), std::ios::binary);
   if (!in) {
      err = "Preview file could not be opened.";
      return false;
   }
   std::vector<unsigned char> b((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
   if (b.size() < 44 || std::memcmp(b.data(), "RIFF", 4) || std::memcmp(b.data() + 8, "WAVE", 4)) {
      err = "Preview is not a WAV file.";
      return false;
   }
   int tag = 0, ch = 0, bits = 0;
   uint32_t sr = 0;
   const unsigned char *data = nullptr;
   size_t dataLen = 0;
   for (size_t p = 12; p + 8 <= b.size();) {
      const uint32_t len = le32(&b[p + 4]);
      const unsigned char *body = &b[p + 8];
      const size_t avail = std::min<size_t>(len, b.size() - (p + 8));
      if (!std::memcmp(&b[p], "fmt ", 4) && avail >= 16) {
         tag = le16(body);
         ch = le16(body + 2);
         sr = le32(body + 4);
         bits = le16(body + 14);
         if (tag == 0xFFFE && avail >= 26) // WAVE_FORMAT_EXTENSIBLE: real tag in the sub-format
            tag = le16(body + 24);
      } else if (!std::memcmp(&b[p], "data", 4)) {
         data = body;
         dataLen = avail; // a streamed file may claim more than it has
         break;
      }
      p += 8 + (size_t)len + (len & 1);
   }
   const bool pcm = tag == 1 && (bits == 16 || bits == 24 || bits == 32), flt = tag == 3 && bits == 32;
   if (!data || ch < 1 || sr == 0 || !(pcm || flt)) {
      err = "Preview format is not supported.";
      return false;
   }
   const size_t bytes = (size_t)bits / 8, frames = dataLen / (bytes * (size_t)ch);
   if (frames < 2) {
      err = "Preview is empty.";
      return false;
   }
   auto sample = [&](size_t f, int c) -> float {
      const unsigned char *s = data + (f * (size_t)ch + (size_t)c) * bytes;
      if (flt) {
         float v;
         std::memcpy(&v, s, 4);
         return v;
      }
      if (bits == 16)
         return (int16_t)le16(s) / 32768.0f;
      if (bits == 24) {
         int32_t v = s[0] | (s[1] << 8) | (s[2] << 16);
         if (v & 0x800000)
            v |= ~0xFFFFFF;
         return v / 8388608.0f;
      }
      return (int32_t)le32(s) / 2147483648.0f;
   };
   std::vector<float> l(frames), r(frames);
   for (size_t f = 0; f < frames; ++f) {
      l[f] = sample(f, 0);
      r[f] = ch > 1 ? sample(f, 1) : l[f];
   }
   if (std::fabs((double)sr - rate) < 0.5) {
      L = std::move(l);
      R = std::move(r);
   } else { // linear resampling is plenty for a preview
      const double step = (double)sr / rate;
      const size_t n = (size_t)((double)frames / step);
      L.assign(n, 0.f);
      R.assign(n, 0.f);
      for (size_t i = 0; i < n; ++i) {
         const double x = (double)i * step;
         const size_t i0 = (size_t)x, i1 = std::min(i0 + 1, frames - 1);
         const float t = (float)(x - (double)i0);
         L[i] = l[i0] + (l[i1] - l[i0]) * t;
         R[i] = r[i0] + (r[i1] - r[i0]) * t;
      }
   }
   // 8 ms fades so starting and stopping do not click
   const size_t fade = std::min<size_t>((size_t)(rate * 0.008), L.size() / 2);
   for (size_t i = 0; i < fade; ++i) {
      const float g = (float)i / (float)fade;
      L[i] *= g;
      R[i] *= g;
      L[L.size() - 1 - i] *= g;
      R[R.size() - 1 - i] *= g;
   }
   return true;
}

bool Audition::play(const PathStr &wavFile, std::string &err) {
   auto clip = std::make_unique<Clip>();
   if (!loadWav(wavFile, rate_.load(), clip->l, clip->r, err))
      return false;
   std::lock_guard<std::mutex> g(mu_);
   playing_.store(false, std::memory_order_release);
   const Clip *raw = clip.get();
   keep_.push_back(std::move(clip));
   while (keep_.size() > 4)
      keep_.pop_front();
   pos_.store(0, std::memory_order_relaxed);
   cur_.store(raw, std::memory_order_release);
   playing_.store(true, std::memory_order_release);
   return true;
}

double Audition::seconds() const {
   const Clip *c = cur_.load(std::memory_order_acquire);
   return c ? (double)c->l.size() / rate_.load() : 0.0;
}

bool Audition::render(float *const *out, uint32_t channels, uint32_t frames) {
   if (!playing_.load(std::memory_order_acquire))
      return false;
   const Clip *c = cur_.load(std::memory_order_acquire);
   if (!c) {
      playing_.store(false, std::memory_order_release);
      return false;
   }
   const uint64_t pos = pos_.load(std::memory_order_relaxed), len = c->l.size();
   for (uint32_t i = 0; i < frames; ++i) {
      const uint64_t k = pos + i;
      const float l = k < len ? c->l[k] : 0.f, r = k < len ? c->r[k] : 0.f;
      if (channels >= 2) {
         out[0][i] = l;
         out[1][i] = r;
         for (uint32_t ch = 2; ch < channels; ++ch)
            out[ch][i] = 0.f;
      } else if (channels == 1) {
         out[0][i] = 0.5f * (l + r);
      }
   }
   pos_.store(pos + frames, std::memory_order_relaxed);
   if (pos + frames >= len)
      playing_.store(false, std::memory_order_release);
   return true;
}

} // namespace ytb
