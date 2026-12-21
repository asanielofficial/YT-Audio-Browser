#pragma once

// GDI drawing for the Classic Look themes (Windows). Reads palette tokens only.

#include "theme.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace ytb {
namespace wpaint {

using theme::Palette;
using theme::Style;

inline COLORREF cr(uint32_t c) { return RGB(theme::red(c), theme::green(c), theme::blue(c)); }

inline void fill(HDC dc, const RECT &r, uint32_t c) {
   HBRUSH b = CreateSolidBrush(cr(c));
   FillRect(dc, &r, b);
   DeleteObject(b);
}

inline RECT deflate(RECT r, int d) {
   r.left += d;
   r.top += d;
   r.right -= d;
   r.bottom -= d;
   return r;
}

// One 1 px ring: top and left in `tl`, bottom and right in `br`.
inline void ring(HDC dc, const RECT &r, uint32_t tl, uint32_t br) {
   fill(dc, RECT{r.left, r.top, r.right, r.top + 1}, tl);
   fill(dc, RECT{r.left, r.top, r.left + 1, r.bottom}, tl);
   fill(dc, RECT{r.left, r.bottom - 1, r.right, r.bottom}, br);
   fill(dc, RECT{r.right - 1, r.top, r.right, r.bottom}, br);
}

// Two-ring bevels (THEMING.md recipes).
inline void raisedEdge(HDC dc, RECT r, const Palette &p) {
   ring(dc, r, p.edge, p.dark_);
   ring(dc, deflate(r, 1), p.light, p.shadow);
}

inline void sunkenEdge(HDC dc, RECT r, const Palette &p) {
   ring(dc, r, p.shadow, p.edge);
   ring(dc, deflate(r, 1), p.dark_, p.light);
}

// A sunken field frame drawn around `slot` (the control sits 2 px inside it).
inline void sunkenFrame(HDC dc, const RECT &slot, const Palette &p) {
   if (p.style == Style::Bevel) {
      sunkenEdge(dc, slot, p);
   } else {
      fill(dc, slot, p.window);
      ring(dc, slot, p.border, p.border);
   }
}

struct Stop {
   double at;
   uint32_t colour;
};

inline uint32_t sample(const Stop *s, int n, double t) {
   if (t <= s[0].at)
      return s[0].colour;
   for (int i = 1; i < n; ++i)
      if (t <= s[i].at) {
         const double span = s[i].at - s[i - 1].at;
         return theme::mixColour(s[i - 1].colour, s[i].colour, span <= 0 ? 1 : (t - s[i - 1].at) / span);
      }
   return s[n - 1].colour;
}

// Vertical gradient, one line per row.
inline void gradient(HDC dc, const RECT &r, const Stop *s, int n) {
   const int h = r.bottom - r.top;
   for (int y = 0; y < h; ++y) {
      RECT row{r.left, r.top + y, r.right, r.top + y + 1};
      fill(dc, row, sample(s, n, h <= 1 ? 0.0 : (double)y / (h - 1)));
   }
}

struct State {
   bool pressed = false, hot = false, focus = false, disabled = false, checked = false;
};

inline uint32_t textColour(const Palette &p, const State &s) {
   return s.disabled ? theme::mixColour(p.text, p.face, 0.5) : p.text;
}

inline void drawLabel(HDC dc, RECT r, const wchar_t *text, uint32_t colour, UINT flags) {
   SetBkMode(dc, TRANSPARENT);
   SetTextColor(dc, cr(colour));
   DrawTextW(dc, text, -1, &r, flags | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
}

// Raised or pressed surface for a button or table header. `outline` is the 1 px edge of the
// Luna and Aero styles; `radius` rounds those corners (0 for headers).
inline void surface(HDC dc, const RECT &rc, const Palette &p, const State &s, uint32_t outline, int radius) {
   if (p.style == Style::Bevel) {
      fill(dc, rc, p.face);
      if (s.pressed)
         sunkenEdge(dc, rc, p);
      else
         raisedEdge(dc, rc, p);
      return;
   }
   const bool luna = p.style == Style::Gel;
   uint32_t top = p.buttonTop, bottom = p.buttonBottom, edge = outline;
   Stop stops[4];
   int n = 2;
   if (s.pressed) {
      stops[0] = {0, theme::darker(p.buttonBottom, 0.08)};
      stops[1] = {1, theme::darker(p.buttonTop, 0.08)};
   } else if (!luna && s.hot) {
      stops[0] = {0, p.hoverTop};
      stops[1] = {1, p.hoverBottom};
      edge = p.hover;
   } else if (luna) {
      stops[0] = {0, top};
      stops[1] = {1, bottom};
   } else {
      stops[0] = {0, top};
      stops[1] = {0.48, theme::darker(top, 0.03)};
      stops[2] = {0.52, theme::brighter(bottom, 0.05)};
      stops[3] = {1, bottom};
      n = 4;
   }
   HRGN rgn = radius > 0 ? CreateRoundRectRgn(rc.left, rc.top, rc.right + 1, rc.bottom + 1, radius * 2 + 1, radius * 2 + 1)
                         : CreateRectRgn(rc.left, rc.top, rc.right, rc.bottom);
   SelectClipRgn(dc, rgn);
   {
      const int h = rc.bottom - rc.top;
      const double dim = p.dark ? 0.5 : 1.0, g = (s.pressed ? 0.3 : 1.0) * p.gloss * dim;
      for (int y = 0; y < h; ++y) {
         const double t = h <= 1 ? 0.0 : (double)y / (h - 1);
         uint32_t c = sample(stops, n, t);
         if (g > 0) { // gloss: white over the upper half (gel fades out by 55%, glass stops at 50%)
            const double k = luna ? (t < 0.55 ? g * (1 - t / 0.55) : 0.0) : (t < 0.5 ? g : 0.0);
            c = theme::mixColour(c, 0xFFFFFF, k);
         }
         if (y == 1 && !s.pressed && p.innerHighlight > 0)
            c = theme::mixColour(c, 0xFFFFFF, p.innerHighlight * dim);
         fill(dc, RECT{rc.left, rc.top + y, rc.right, rc.top + y + 1}, c);
      }
   }
   if (luna && s.hot && !s.pressed) { // Luna's hover ring
      ring(dc, deflate(rc, 1), p.hover, p.hover);
      ring(dc, deflate(rc, 2), p.hover, p.hover);
   }
   SelectClipRgn(dc, nullptr);
   HBRUSH eb = CreateSolidBrush(cr(edge));
   FrameRgn(dc, rgn, eb, 1, 1);
   DeleteObject(eb);
   DeleteObject(rgn);
}

inline void pushButton(HDC dc, const RECT &rc, const Palette &p, const State &s, const wchar_t *text) {
   fill(dc, rc, p.face); // behind the rounded corners
   surface(dc, rc, p, s, p.buttonOutline, p.style == Style::Bevel ? 0 : 3);
   RECT t = deflate(rc, 3);
   if (s.pressed && p.style == Style::Bevel)
      OffsetRect(&t, 1, 1);
   drawLabel(dc, t, text, textColour(p, s), DT_CENTER);
   if (s.focus)
      DrawFocusRect(dc, &(t = deflate(rc, 4)));
}

inline void checkBox(HDC dc, const RECT &rc, const Palette &p, const State &s, const wchar_t *text, int box,
                     int gap) {
   fill(dc, rc, p.face);
   const int top = rc.top + ((rc.bottom - rc.top) - box) / 2;
   RECT b{rc.left + 1, top, rc.left + 1 + box, top + box};
   if (p.style == Style::Bevel) {
      sunkenEdge(dc, b, p);
      fill(dc, deflate(b, 2), s.disabled ? p.face : p.window);
   } else {
      fill(dc, b, s.disabled ? p.face : p.window);
      ring(dc, b, p.border, p.border);
   }
   if (s.checked) {
      const double k = box / 13.0;
      HPEN pen = CreatePen(PS_SOLID, std::max(1, (int)std::lround(1.8 * k)), cr(textColour(p, s)));
      HGDIOBJ old = SelectObject(dc, pen);
      MoveToEx(dc, b.left + (int)std::lround(3 * k), b.top + (int)std::lround(6.8 * k), nullptr);
      LineTo(dc, b.left + (int)std::lround(5.4 * k), b.top + (int)std::lround(9.2 * k));
      LineTo(dc, b.left + (int)std::lround(10 * k) + 1, b.top + (int)std::lround(3.8 * k) - 1);
      SelectObject(dc, old);
      DeleteObject(pen);
   }
   RECT t{b.right + gap, rc.top, rc.right, rc.bottom};
   drawLabel(dc, t, text, textColour(p, s), DT_LEFT);
   if (s.focus) {
      RECT f = t;
      SIZE sz{};
      GetTextExtentPoint32W(dc, text, (int)wcslen(text), &sz);
      f.left -= 2;
      f.right = std::min<LONG>(rc.right, f.left + sz.cx + 4);
      f.top = rc.top + ((rc.bottom - rc.top) - sz.cy) / 2 - 1;
      f.bottom = f.top + sz.cy + 2;
      DrawFocusRect(dc, &f);
   }
}

// A column header cell.
inline void headerCell(HDC dc, const RECT &rc, const Palette &p, const wchar_t *text, bool pressed) {
   State s;
   s.pressed = pressed;
   surface(dc, rc, p, s, p.shadow, 0);
   RECT t = deflate(rc, 4);
   t.left += 2;
   drawLabel(dc, t, text, p.text, DT_LEFT);
}

} // namespace wpaint
} // namespace ytb
