#include "source_editor.h"
#include "app.h"

#include <FL/Fl.H>
#include <FL/fl_utf8.h>
#include <algorithm>

namespace vm8
{
bool normalize_source(std::string &text)
{
  if (text.size() > ASSEMBLY_SOURCE_CAPACITY || text.find('\0') != std::string::npos ||
      !fl_utf8test(text.data(), static_cast<unsigned>(text.size())))
  {
    return false;
  }
  for (auto pos = text.find('\r'); pos != std::string::npos; pos = text.find('\r', pos + 1))
  {
    if (pos + 1 == text.size() || text[pos + 1] != '\n')
    {
      return false;
    }
  }
  if (text.compare(0, 3, "\xEF\xBB\xBF") == 0)
  {
    text.erase(0, 3);
  }
  text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
  return true;
}

SourceEditor::SourceEditor(App &app) : Fl_Text_Editor(0, 0, 1, 1), app_(app)
{
}

bool SourceEditor::fits(size_t bytes)
{
  int start, end;
  const int selected = buffer()->selection_position(&start, &end) ? end - start : 0;
  if (bytes + static_cast<size_t>(buffer()->length() - selected) <= ASSEMBLY_SOURCE_CAPACITY)
  {
    return true;
  }
  app_.set_status("Edit cancelled / Source limit is 65536 UTF-8 bytes");
  return false;
}

bool SourceEditor::paste_text(std::string text)
{
  if (!normalize_source(text))
  {
    app_.set_status("Paste cancelled / Use UTF-8, LF or CRLF, no NUL and at most 65536 bytes");
    return false;
  }
  if (text.empty() || !fits(text.size()))
  {
    return false;
  }
  int start = insert_position(), end = start;
  if (buffer()->selected())
  {
    buffer()->selection_position(&start, &end);
  }
  buffer()->replace(start, end, text.c_str());
  insert_position(start + static_cast<int>(text.size()));
  show_insert_position();
  set_changed();
  return true;
}

int SourceEditor::handle(int event)
{
  if (event == FL_PASTE && Fl::event_text())
  {
    const auto bytes = static_cast<size_t>(Fl::event_length());
    if (bytes > ASSEMBLY_SOURCE_CAPACITY)
    {
      app_.set_status("Paste cancelled / Source limit is 65536 UTF-8 bytes");
      return 1;
    }
    paste_text(std::string(Fl::event_text(), bytes));
    return 1;
  }
  // FLTK's default paste removes the selection before the clipboard arrives.
  // Defer replacement so failed requests leave the document and selection intact.
  if (event == FL_PUSH && Fl::event_button() == FL_RIGHT_MOUSE)
  {
    take_focus();
    switch (handle_rmb(0))
    {
      case 1:
        kf_cut(0, this);
        break;
      case 2:
        kf_copy(0, this);
        break;
      case 3:
        Fl::paste(*this, 1);
        break;
    }
    return 1;
  }
  if (event == FL_KEYDOWN)
  {
    const int key = Fl::event_key();
    const int modifiers = Fl::event_state() & (FL_CTRL | FL_ALT | FL_SHIFT | FL_META);
    const bool enter = key == FL_Enter || key == FL_KP_Enter;
    if (enter && modifiers == FL_CTRL)
    {
      app_.act(Action::Assemble);
      return 1;
    }
    if ((modifiers == FL_CTRL && key == 'v') || (modifiers == FL_SHIFT && key == FL_Insert))
    {
      Fl::paste(*this, 1);
      return 1;
    }
    if (enter || key == FL_Tab)
    {
      if (!fits(1))
      {
        return 1;
      }
    }
    else if (Fl::event_length() > 0 && static_cast<unsigned char>(Fl::event_text()[0]) >= 32 &&
             key != FL_Delete && !fits(static_cast<size_t>(Fl::event_length())))
    {
      return 1;
    }
  }
  return Fl_Text_Editor::handle(event);
}
}
