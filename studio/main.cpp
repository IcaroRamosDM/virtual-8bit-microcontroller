#include "app.h"
#include <FL/Fl.H>
#include <cstring>

#if defined(__linux__)
#include "font_session.h"
#include <FL/platform.H>
#include <cstdio>
#include <X11/Xft/Xft.h>

namespace
{
// Destroy the app and its widgets before releasing fonts, then close X11.
struct FontSession
{
  ~FontSession()
  {
    vm8_release_fonts();
    if (fl_display != nullptr)
    {
      fl_close_display();
      fl_display = nullptr;
    }
    FcFini();
  }
};
} // namespace
#endif

int main(int argc, char **argv)
{
  if (argc == 2 && std::strcmp(argv[1], "--self-test") == 0)
  {
    return vm8::self_test();
  }
#if defined(__linux__)
  // FLTK may query fonts while applying the theme, before the first window opens.
  if (!XftInit(nullptr))
  {
    std::fputs("Could not initialize Fontconfig.\n", stderr);
    return 1;
  }
  FontSession fonts;
#endif
  vm8::configure_theme();
  vm8::App app;
  if (argc == 3 && std::strcmp(argv[1], "--ui-smoke-test") == 0)
  {
    return app.smoke_test(argv[2]);
  }
  if (argc == 2 && std::strcmp(argv[1], "--ui-shortcut-test") == 0)
  {
    return app.shortcut_test();
  }
  app.show();
  return Fl::run();
}
