#pragma once

#include "flow_lesson.h"
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Text_Display.H>

namespace vm8
{
class App;
class FlowCanvas;

class FlowWindow : public Fl_Double_Window
{
public:
  explicit FlowWindow(App &owner);
  ~FlowWindow() override;
  void open(bool processor);
  void resize(int x, int y, int width, int height) override;
  int handle(int event) override;

private:
  friend class FlowCanvas;
  friend class App;
  App &app_;
  bool processor_ = false;
  FlowLesson lesson_;
  std::vector<int> history_;
  int selected_ = 0;
  Fl_Text_Buffer listing_;
  FlowCanvas *canvas_;
  Fl_Scrollbar *scroll_;
  Fl_Box *status_;
  Fl_Box *selection_;
  Fl_Box *description_;
  Fl_Box *guide_;
  Fl_Button *program_;
  Fl_Button *processor_button_;
  Fl_Button *close_;
  Fl_Button *back_;
  Fl_Button *source_;
  Fl_Button *routes_[2];
  Fl_Choice *destinations_;
  Fl_Box *paper_;
  Fl_Text_Display *instructions_;

  void layout();
  void select(int index);
  void follow(int route);
  void update_details();
  void go_back();
  void show_source();
};

class FlowCanvas : public Fl_Widget
{
public:
  explicit FlowCanvas(FlowWindow &parent);
  void fit(bool reveal);
  void draw() override;
  int handle(int event) override;

private:
  FlowWindow &parent_;
  int stride_ = 0;
  int origin_ = 0;
  int margin_ = 0;
  int top(int index) const;
  void draw_route(int index, const Route &route, int lane, bool inline_edge) const;
  void draw_node(int index) const;
};
}
