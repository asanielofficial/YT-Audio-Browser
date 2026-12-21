// Generated from themes.json by scripts/gen_theme_data.py. Do not edit by hand.
#pragma once
#include <cstdint>

namespace ytb { namespace theme { namespace data {

constexpr int kTokenCount = 17;
constexpr int kEffectCount = 15;
// Token order: face, window, text, light, shadow, dark, edge, border, selection, selectionText, title1, title2, titleText, wave, buttonTop, buttonBottom, hover
// Effect order: radius, titleRadius, gloss, innerHighlight, glow, titleSheen, windowSheen, windowGradient, selectionLift, selectionSink, selectionOutline, selectionRim, selectionGloss, inactiveSelection, fieldShade
struct RawTheme { const char *id; const char *name; const char *style; uint32_t light[kTokenCount]; uint32_t dark[kTokenCount]; };
struct RawColour { const char *id; const char *name; uint32_t value; };

constexpr RawTheme kThemes[] = {
    {"bevel", "Bevel", "bevel",
     {0xC0C0C0, 0xFFFFFF, 0x000000, 0xDFDFDF, 0x808080, 0x000000, 0xFFFFFF, 0x808080, 0x000080, 0xFFFFFF, 0x000080, 0x1084D0, 0xFFFFFF, 0x000080, 0xC0C0C0, 0xC0C0C0, 0xC0C0C0},
     {0x3C3C3C, 0x1E1E1E, 0xE4E4E4, 0x4A4A4A, 0x1A1A1A, 0x000000, 0x707070, 0x707070, 0x2F62B5, 0xFFFFFF, 0x101850, 0x2A5A8A, 0xFFFFFF, 0x6FB3FF, 0x3C3C3C, 0x3C3C3C, 0x3C3C3C}},
    {"gel", "Gel", "gel",
     {0xECE9D8, 0xFFFFFF, 0x000000, 0xF6F5EE, 0xACA899, 0x716F64, 0xFFFFFF, 0x7F9DB9, 0x316AC5, 0xFFFFFF, 0x3A93FF, 0x0053E1, 0xFFFFFF, 0x316AC5, 0xFFFFFF, 0xE3E1D4, 0xF8B331},
     {0x37352E, 0x1F1E1A, 0xECE9DC, 0x45433A, 0x1A1916, 0x8A8674, 0x5C594D, 0x5D7391, 0x316AC5, 0xFFFFFF, 0x2468C4, 0x0A2F78, 0xFFFFFF, 0x6EA8FF, 0x56534A, 0x3C3A33, 0xC98F24}},
    {"glass", "Glass", "glass",
     {0xF0F0F0, 0xFFFFFF, 0x000000, 0xE8E8E8, 0xC8C8C8, 0x707070, 0xFFFFFF, 0xABADB3, 0x3399FF, 0xFFFFFF, 0xD6E6F7, 0xA9C4E0, 0x000000, 0x2B78C5, 0xF3F3F3, 0xD2D2D2, 0x3C7FB1},
     {0x2D2F33, 0x1B1D20, 0xE6E9EE, 0x3A3D42, 0x141517, 0x7A808A, 0x50545B, 0x4D525A, 0x2F7FD1, 0xFFFFFF, 0x45596E, 0x232F3D, 0xFFFFFF, 0x62B0F5, 0x4A4E55, 0x33363C, 0x4F9FD6}},
};
constexpr int kThemeCount = 3;

// Per style (bevel, gel, glass)
constexpr float kEffects[3][kEffectCount] = {
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f, 0.0f},
    {3.0f, 7.0f, 0.28f, 0.55f, 0.6f, 0.18f, 0.0f, 0.03f, 0.18f, 0.12f, 0.4f, 0.33f, 0.0f, 0.55f, 0.08f},
    {3.0f, 6.0f, 0.45f, 0.7f, 0.8f, 0.4f, 0.22f, 0.06f, 0.1f, 0.15f, 0.4f, 0.32f, 0.27f, 0.55f, 0.08f},
};

constexpr RawColour kColours[] = {
    {"teal", "Teal", 0x0F7C80},
    {"green", "Green", 0x3A7D32},
    {"purple", "Purple", 0x6B3FA0},
    {"red", "Red", 0xB03038},
    {"orange", "Orange", 0xB35C00},
    {"graphite", "Graphite", 0x5F6368},
};
constexpr int kColourCount = 6;

}}} // namespace ytb::theme::data
