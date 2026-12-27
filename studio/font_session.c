#include "font_session.h"
#include <X11/Xft/Xft.h>
#include <stdlib.h>

// Static FLTK 1.4.5 leaves its Xft descriptors open. Each successful open
// owns a reference, even if Xft returns the same face for multiple sizes.
// Only the GUI thread acquires these references, on a single live display.
typedef struct FontReference
{
  Display *display;
  XftFont *font;
  struct FontReference *next;
} FontReference;

static FontReference *references;

extern XftFont *__real_XftFontOpenPattern(Display *display, FcPattern *pattern);
extern void __real_XftFontClose(Display *display, XftFont *font);

XftFont *__wrap_XftFontOpenPattern(Display *display, FcPattern *pattern)
{
  XftFont *font = __real_XftFontOpenPattern(display, pattern);
  if (font == NULL)
  {
    return NULL;
  }
  FontReference *entry = malloc(sizeof(*entry));
  if (entry == NULL)
  {
    __real_XftFontClose(display, font);
    return NULL;
  }
  *entry = (FontReference){display, font, references};
  references = entry;
  return font;
}

void __wrap_XftFontClose(Display *display, XftFont *font)
{
  FontReference **link = &references;
  while (*link != NULL)
  {
    FontReference *entry = *link;
    if (entry->display == display && entry->font == font)
    {
      *link = entry->next;
      free(entry);
      break;
    }
    link = &entry->next;
  }
  __real_XftFontClose(display, font);
}

void vm8_release_fonts(void)
{
  while (references != NULL)
  {
    FontReference *entry = references;
    references = entry->next;
    __real_XftFontClose(entry->display, entry->font);
    free(entry);
  }
}
