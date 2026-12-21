#include "theme.h"

#include "theme_data.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ytb {
namespace theme {
namespace {

uint32_t rgb(int r, int g, int b) {
   auto cl = [](int v) { return (uint32_t)std::min(255, std::max(0, v)); };
   return (cl(r) << 16) | (cl(g) << 8) | cl(b);
}

struct Hsb {
   double h, s, b;
};

Hsb toHsb(uint32_t c) {
   const double r = red(c) / 255.0, g = green(c) / 255.0, b = blue(c) / 255.0;
   const double mx = std::max({r, g, b}), mn = std::min({r, g, b}), d = mx - mn;
   Hsb o{0, mx <= 0 ? 0 : d / mx, mx};
   if (d > 0) {
      if (mx == r)
         o.h = std::fmod((g - b) / d, 6.0);
      else if (mx == g)
         o.h = (b - r) / d + 2;
      else
         o.h = (r - g) / d + 4;
      o.h /= 6.0;
      if (o.h < 0)
         o.h += 1;
   }
   return o;
}

uint32_t fromHsb(double h, double s, double v) {
   h = h - std::floor(h);
   const double c = v * s, x = c * (1 - std::fabs(std::fmod(h * 6, 2.0) - 1)), m = v - c;
   double r = 0, g = 0, b = 0;
   switch ((int)(h * 6)) {
   case 0: r = c; g = x; break;
   case 1: r = x; g = c; break;
   case 2: g = c; b = x; break;
   case 3: g = x; b = c; break;
   case 4: r = x; b = c; break;
   default: r = c; b = x; break;
   }
   return rgb((int)std::lround((r + m) * 255), (int)std::lround((g + m) * 255), (int)std::lround((b + m) * 255));
}

double lin(int v) {
   const double c = v / 255.0;
   return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double luminance(uint32_t c) { return 0.2126 * lin(red(c)) + 0.7152 * lin(green(c)) + 0.0722 * lin(blue(c)); }

// The accent's hue at a saturation scaled by `strength`, with brightness found so the relative
// luminance matches `c`. If full brightness is still too dark, the saturation is lowered.
uint32_t tint(uint32_t c, const Hsb &accent, double strength) {
   const double target = luminance(c);
   double sat = toHsb(c).s * strength;
   auto at = [&](double s, double v) { return luminance(fromHsb(accent.h, s, v)); };
   if (at(sat, 1.0) < target) {
      double lo = 0, hi = sat; // lower the saturation until full brightness reaches the target
      for (int i = 0; i < 30; ++i) {
         const double mid = (lo + hi) / 2;
         (at(mid, 1.0) >= target ? lo : hi) = mid;
      }
      sat = lo;
      return fromHsb(accent.h, sat, 1.0);
   }
   double lo = 0, hi = 1;
   for (int i = 0; i < 30; ++i) {
      const double mid = (lo + hi) / 2;
      (at(sat, mid) < target ? lo : hi) = mid;
   }
   return fromHsb(accent.h, sat, hi);
}

uint32_t withSat(uint32_t c, double k) {
   const Hsb h = toHsb(c);
   return fromHsb(h.h, std::min(1.0, h.s * k), h.b);
}

uint32_t bw(uint32_t on) { return contrastRatio(0xFFFFFF, on) >= contrastRatio(0x000000, on) ? 0xFFFFFF : 0x000000; }

} // namespace

const std::vector<Choice> &themes() {
   static const std::vector<Choice> v = [] {
      std::vector<Choice> o;
      for (int i = 0; i < data::kThemeCount; ++i)
         o.push_back({data::kThemes[i].id, data::kThemes[i].name});
      return o;
   }();
   return v;
}

const std::vector<Choice> &colours() {
   static const std::vector<Choice> v = [] {
      std::vector<Choice> o{{"default", "Default"}};
      for (int i = 0; i < data::kColourCount; ++i)
         o.push_back({data::kColours[i].id, data::kColours[i].name});
      return o;
   }();
   return v;
}

uint32_t darker(uint32_t c, double a) {
   return rgb((int)std::lround(red(c) / (1 + a)), (int)std::lround(green(c) / (1 + a)),
              (int)std::lround(blue(c) / (1 + a)));
}

uint32_t brighter(uint32_t c, double a) {
   auto f = [&](int v) { return (int)std::lround(255 - (255 - v) / (1 + a)); };
   return rgb(f(red(c)), f(green(c)), f(blue(c)));
}

uint32_t mixColour(uint32_t a, uint32_t b, double t) {
   auto f = [&](int x, int y) { return (int)std::lround(x + (y - x) * t); };
   return rgb(f(red(a), red(b)), f(green(a), green(b)), f(blue(a), blue(b)));
}

double contrastRatio(uint32_t a, uint32_t b) {
   const double la = luminance(a), lb = luminance(b);
   return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

std::string cssHex(uint32_t c) {
   char b[16];
   std::snprintf(b, sizeof b, "#%02x%02x%02x", red(c), green(c), blue(c));
   return b;
}

std::string canonicalId(const std::string &id) {
   return id == "classic" ? "bevel" : id == "luna" ? "gel" : id == "aero" ? "glass" : id;
}

SelectionLook selectionLook(const Palette &p, bool active) {
   const uint32_t base = active ? p.selection : mixColour(withSat(p.selection, 0.3), p.face, p.inactiveSelection);
   const double dim = p.dark ? 0.5 : 1.0;
   SelectionLook l{};
   l.top = p.selectionLift > 0 ? brighter(base, p.selectionLift) : base;
   l.bottom = p.selectionSink > 0 ? darker(base, p.selectionSink) : base;
   l.hasGradient = p.selectionLift > 0 || p.selectionSink > 0;
   l.hasOutline = p.selectionOutline > 0;
   l.outline = darker(base, p.selectionOutline * (active ? 1.0 : 0.625));
   l.rimAlpha = (float)(p.selectionRim * dim);
   l.glossAlpha = (float)(p.selectionGloss * dim);
   l.radius = p.radius;
   return l;
}

float fieldShadeOf(const Palette &p) { return std::min(1.0f, p.fieldShade * (p.dark ? 3.75f : 1.0f)); }

Palette resolve(const std::string &themeIdIn, bool dark, const std::string &colourId) {
   const std::string themeId = canonicalId(themeIdIn);
   int ti = 0; // an unknown id falls back to bevel (index 0)
   for (int i = 0; i < data::kThemeCount; ++i)
      if (themeId == data::kThemes[i].id)
         ti = i;
   const data::RawTheme &rt = data::kThemes[ti];
   const uint32_t *t = dark ? rt.dark : rt.light;

   Palette p;
   const std::string style = rt.style;
   p.style = style == "gel" ? Style::Gel : style == "glass" ? Style::Glass : Style::Bevel;
   {
      const float *fx = data::kEffects[(int)p.style];
      p.radius = fx[0]; p.titleRadius = fx[1]; p.gloss = fx[2]; p.innerHighlight = fx[3]; p.glow = fx[4];
      p.titleSheen = fx[5]; p.windowSheen = fx[6]; p.windowGradient = fx[7]; p.selectionLift = fx[8];
      p.selectionSink = fx[9]; p.selectionOutline = fx[10]; p.selectionRim = fx[11]; p.selectionGloss = fx[12];
      p.inactiveSelection = fx[13]; p.fieldShade = fx[14];
   }
   p.dark = dark;
   p.face = t[0]; p.window = t[1]; p.text = t[2]; p.light = t[3]; p.shadow = t[4]; p.dark_ = t[5];
   p.edge = t[6]; p.border = t[7]; p.selection = t[8]; p.selectionText = t[9]; p.title1 = t[10];
   p.title2 = t[11]; p.titleText = t[12]; p.wave = t[13]; p.buttonTop = t[14];
   p.buttonBottom = t[15]; p.hover = t[16];

   // Section 4 fixed values
   p.buttonOutline = p.style == Style::Gel ? (dark ? 0x6D8FC2 : 0x24518F) : p.dark_;
   p.hoverTop = dark ? 0x40637F : 0xEAF6FD;
   p.hoverBottom = dark ? 0x27465F : 0xA7D9F5;

   for (int i = 0; i < data::kColourCount; ++i) {
      if (colourId != data::kColours[i].id)
         continue;
      const uint32_t accent = data::kColours[i].value;
      const Hsb ah = toHsb(accent);
      const double strength = std::min(1.0, 2 * ah.s);
      p.selection = accent;
      p.selectionText = bw(accent);
      p.wave = dark ? brighter(accent, 0.5) : accent;
      p.title1 = tint(p.title1, ah, strength);
      p.title2 = tint(p.title2, ah, strength);
      p.border = tint(p.border, ah, strength);
      if (std::min(contrastRatio(p.titleText, p.title1), contrastRatio(p.titleText, p.title2)) < 3.0) {
         const double w = std::min(contrastRatio(0xFFFFFF, p.title1), contrastRatio(0xFFFFFF, p.title2));
         const double k = std::min(contrastRatio(0x000000, p.title1), contrastRatio(0x000000, p.title2));
         p.titleText = w >= k ? 0xFFFFFF : 0x000000;
      }
      if (p.style != Style::Bevel)
         p.buttonOutline = tint(p.buttonOutline, ah, strength);
      if (p.style == Style::Glass) {
         p.hover = tint(p.hover, ah, strength);
         p.hoverTop = tint(p.hoverTop, ah, strength);
         p.hoverBottom = tint(p.hoverBottom, ah, strength);
      }
      break;
   }
   return p;
}

} // namespace theme
} // namespace ytb
