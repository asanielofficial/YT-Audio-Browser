#pragma once

#include <windows.h>

#include <cstdint>
#include <memory>

namespace ytb {

class Audition;

// Embedded Win32 view: search box, site toggles, results list, download
// controls and a list of downloaded files that can be dragged into the DAW.
class Gui {
 public:
   explicit Gui(Audition *audition);
   ~Gui();

   bool attach(HWND parent);
   void show();
   void hide();
   void size(uint32_t &w, uint32_t &h) const;
   void adjustSize(uint32_t &w, uint32_t &h) const; // clamps to the minimum
   void setSize(uint32_t w, uint32_t h);
   void minSize(uint32_t &w, uint32_t &h) const;

   static void unregisterWindowClass();

 private:
   struct Impl;
   std::unique_ptr<Impl> d;
};

} // namespace ytb
