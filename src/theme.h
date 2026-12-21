#pragma once

// Classic Look theming (see THEMING.md / themes.json): Mode + Theme + Color -> one Palette of
// semantic tokens. UI code reads tokens by role and never uses colour literals.

#include <cstdint>
#include <string>
#include <vector>

namespace ytb {
namespace theme {

enum class Style { Bevel, Gel, Glass };

struct Palette {
   Style style = Style::Bevel;
   bool dark = false;
   // 0xRRGGBB
   uint32_t face, window, text, light, shadow, dark_, edge, border, selection, selectionText, title1,
       title2, titleText, wave, buttonTop, buttonBottom, hover;
   // Optional tokens (section 4 fixed values unless tinted by a Color)
   uint32_t buttonOutline, hoverTop, hoverBottom;
   // Gradients and overlays of the style (themes.json "effects"); radii in px, the rest 0..1.
   float radius, titleRadius, gloss, innerHighlight, glow, titleSheen, windowSheen, windowGradient,
       selectionLift, selectionSink, selectionOutline, selectionRim, selectionGloss, inactiveSelection,
       fieldShade;
};

struct Choice {
   std::string id, name;
};

const std::vector<Choice> &themes();  // bevel, gel, glass
const std::vector<Choice> &colours(); // default first, then teal ... graphite

// Unknown theme falls back to bevel, unknown colour to default. The mode is kept.
// Ids from earlier versions still work: classic is bevel, luna is gel, aero is glass.
std::string canonicalId(const std::string &id);
Palette resolve(const std::string &themeId, bool dark, const std::string &colourId);

uint32_t darker(uint32_t c, double a);   // c / (1 + a)
uint32_t brighter(uint32_t c, double a); // 255 - (255 - c) / (1 + a)
uint32_t mixColour(uint32_t a, uint32_t b, double t); // t = 0 gives a, 1 gives b
double contrastRatio(uint32_t a, uint32_t b);

inline int red(uint32_t c) { return (c >> 16) & 255; }
inline int green(uint32_t c) { return (c >> 8) & 255; }
inline int blue(uint32_t c) { return c & 255; }
std::string cssHex(uint32_t c); // "#rrggbb"

// What a selection looks like (spec "Selection"): fill gradient, outline, white rim and gloss strengths.
struct SelectionLook {
   uint32_t top, bottom, outline;
   float rimAlpha, glossAlpha, radius;
   bool hasOutline, hasGradient;
};
SelectionLook selectionLook(const Palette &p, bool active);
// Strength (0..1) of the shadow just inside the top edge of fields and lists.
float fieldShadeOf(const Palette &p);

// The user's choice, persisted as Theme / DarkMode / Colour.
struct Choice3 {
   std::string theme = "bevel";
   bool dark = false;
   std::string colour = "default";
};

} // namespace theme
} // namespace ytb
