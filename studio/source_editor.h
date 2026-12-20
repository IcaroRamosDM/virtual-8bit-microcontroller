#pragma once

#include <FL/Fl_Text_Editor.H>
#include <string>

namespace vm8
{
class App;

bool normalize_source(std::string &text);

class SourceEditor : public Fl_Text_Editor
{
public:
  explicit SourceEditor(App &app);
  int handle(int event) override;
  bool paste_text(std::string text);

private:
  App &app_;
  bool fits(size_t bytes);
};
}
