#include "theme.h"

#include <FL/Fl.H>

namespace vm8
{
void set_identity_colors(bool enabled)
{
  // Reserve the saturated blue and violet for fills. Small labels need
  // brighter tints against the dark workbench.
  const auto color = [enabled](Fl_Color slot, unsigned classic, unsigned identity)
  {
    const unsigned rgb = enabled ? identity : classic;
    Fl::set_color(slot,
                  static_cast<uchar>(rgb >> 16),
                  static_cast<uchar>(rgb >> 8),
                  static_cast<uchar>(rgb));
  };
  color(BACKGROUND, 0x111722, 0x10100F);
  color(PANEL, 0x192230, 0x181816);
  color(EDITOR, 0x0C121B, 0x070707);
  color(FOREGROUND, 0xE1E9F2, 0xF5F5F3);
  color(MUTED, 0x8FA0B5, 0xADAEB8);
  color(ACCENT, 0x40D5BE, 0xFFD21A);
  color(BLUE, 0x7CBCFF, 0x73BBFF);
  color(YELLOW, 0xF0CE80, 0xC9A6FF);
  color(RED, 0xFF7E7E, 0xFF8A87);
  color(EXECUTING, 0x1D4442, 0x143465);
  color(ERROR_LINE, 0x482D30, 0x50212D);
  color(SELECTION, 0x2D4D6B, 0x492585);
  color(TOPIC, 0x1D534F, 0x7427F3);
  color(PRIMARY, 0x40D5BE, 0x0254FD);
  color(ON_PRIMARY, 0x0C121B, 0xFFFFFF);
  color(LINK, 0x40D5BE, 0x0B81FF);
  static const Fl_Color classic_selection = Fl::get_color(FL_SELECTION_COLOR);
  Fl::set_color(FL_SELECTION_COLOR, enabled ? fl_rgb_color(0x74, 0x27, 0xF3) : classic_selection);
  const auto apply = [](Fl_Color slot, void (*set)(uchar, uchar, uchar))
  {
    uchar r, g, b;
    Fl::get_color(slot, r, g, b);
    set(r, g, b);
  };
  apply(PANEL, Fl::background);
  apply(EDITOR, Fl::background2);
  apply(FOREGROUND, Fl::foreground);
  Fl::redraw();
}
}
