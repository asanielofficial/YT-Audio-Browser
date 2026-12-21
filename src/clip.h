#pragma once

// Clip selection for downloads: "1:23" to "1:41" -> yt-dlp --download-sections "*83-101".

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace ytb {

struct ClipSpec {
   std::string section; // yt-dlp --download-sections value, empty = whole track
   std::string tag;     // file name suffix, e.g. " (1m23s-1m41s)"
   bool exact = false;  // cut on the exact time (re-encodes around the cut)
};

// "83", "83.5", "1:23", "1:02:03" -> seconds. Blank text is "unset" (ok = true, secs = -1).
inline bool parseClipTime(const std::string &text, double &secs) {
   size_t b = 0, e = text.size();
   while (b < e && (text[b] == ' ' || text[b] == '\t'))
      ++b;
   while (e > b && (text[e - 1] == ' ' || text[e - 1] == '\t'))
      --e;
   if (b == e) {
      secs = -1;
      return true;
   }
   double total = 0;
   int parts = 0;
   size_t i = b;
   while (i <= e) {
      size_t j = text.find(':', i);
      if (j == std::string::npos || j > e)
         j = e;
      const std::string tok = text.substr(i, j - i);
      if (tok.empty() || ++parts > 3)
         return false;
      char *end = nullptr;
      double v = std::strtod(tok.c_str(), &end);
      if (!end || *end != '\0' || v < 0 || !std::isfinite(v))
         return false;
      total = total * 60 + v;
      if (j == e)
         break;
      i = j + 1;
   }
   secs = total;
   return true;
}

inline std::string clipLabel(double s) {
   const long t = (long)(s + 0.5);
   char b[48];
   if (t >= 3600)
      std::snprintf(b, sizeof b, "%ldh%02ldm%02lds", t / 3600, (t / 60) % 60, t % 60);
   else
      std::snprintf(b, sizeof b, "%ldm%02lds", t / 60, t % 60);
   return b;
}

// Builds the spec from the two text fields. On bad input returns false with `err` set.
inline bool makeClip(const std::string &startText, const std::string &endText, bool exact,
                     ClipSpec &out, std::string &err) {
   out = ClipSpec{};
   double a = -1, b = -1;
   if (!parseClipTime(startText, a)) {
      err = "Clip start is not a time. Use 83, 1:23 or 1:02:03.";
      return false;
   }
   if (!parseClipTime(endText, b)) {
      err = "Clip end is not a time. Use 83, 1:23 or 1:02:03.";
      return false;
   }
   if (a < 0 && b < 0)
      return true; // whole track
   if (a < 0)
      a = 0;
   if (b >= 0 && b <= a) {
      err = "Clip end must be after the start.";
      return false;
   }
   char buf[96];
   if (b >= 0)
      std::snprintf(buf, sizeof buf, "*%.3f-%.3f", a, b);
   else
      std::snprintf(buf, sizeof buf, "*%.3f-inf", a);
   out.section = buf;
   out.tag = " (" + clipLabel(a) + "-" + (b >= 0 ? clipLabel(b) : std::string("end")) + ")";
   out.exact = exact;
   return true;
}

// Where an audition starts and how long it runs: the clip's start (else 0), at most 30 s, or up to the
// clip's end if that comes sooner. Blank times are fine.
inline bool previewWindow(const std::string &startText, const std::string &endText, double &start, int &secs,
                          std::string &err) {
   ClipSpec c;
   if (!makeClip(startText, endText, false, c, err))
      return false;
   double a = -1, b = -1;
   parseClipTime(startText, a);
   parseClipTime(endText, b);
   start = a < 0 ? 0 : a;
   secs = 30;
   if (b >= 0)
      secs = (int)std::ceil(std::min(30.0, b - start));
   if (secs < 1)
      secs = 1;
   return true;
}

} // namespace ytb
