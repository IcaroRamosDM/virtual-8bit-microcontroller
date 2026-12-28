#pragma once

#include <FL/Enumerations.H>

namespace vm8
{
// FLTK's application color slots let the editor, syntax table and open windows
// change together. Existing widgets never need to be recreated.
enum ThemeColor : Fl_Color
{
  BACKGROUND = FL_FREE_COLOR,
  PANEL,
  EDITOR,
  FOREGROUND,
  MUTED,
  ACCENT,
  BLUE,
  YELLOW,
  RED,
  EXECUTING,
  ERROR_LINE,
  SELECTION,
  TOPIC,
  PRIMARY,
  ON_PRIMARY,
  LINK
};
static_assert(LINK < FL_FREE_COLOR + FL_NUM_FREE_COLOR);
void set_identity_colors(bool enabled);
}
