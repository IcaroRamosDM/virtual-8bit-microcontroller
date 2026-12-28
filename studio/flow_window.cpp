#include "flow_window.h"
#include "app.h"
#include "theme.h"

#include <FL/Fl.H>
#include <FL/fl_draw.H>
#include <algorithm>

namespace vm8
{
namespace
{
constexpr int PAD = 20;
constexpr int TOP = 101;
constexpr int FOOTER = 46;
constexpr int BUTTON_HEIGHT = 34;

Fl_Box *caption(const char *text, Fl_Color color, int size, bool bold = false)
{
  auto *box = new Fl_Box(0, 0, 1, 1, text);
  box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
  box->labelcolor(color);
  box->labelsize(size);
  box->labelfont(bold ? FL_HELVETICA_BOLD : FL_HELVETICA);
  return box;
}

Fl_Button *button(const char *label, Fl_Callback *callback, void *context)
{
  auto *item = new Fl_Button(0, 0, 1, 1, label);
  item->box(FL_FLAT_BOX);
  item->color(PANEL);
  item->labelcolor(FOREGROUND);
  item->labelfont(FL_HELVETICA_BOLD);
  item->labelsize(13);
  item->callback(callback, context);
  return item;
}

void emphasize(Fl_Button *item, bool active)
{
  item->color(active ? PRIMARY : PANEL);
  item->labelcolor(active ? ON_PRIMARY : FOREGROUND);
  item->redraw();
}
}

FlowWindow::FlowWindow(App &owner)
    : Fl_Double_Window(1180, 834, "VM8 Studio | Flowcharts"), app_(owner)
{
  size_range(840, 540);
  color(BACKGROUND);
  set_modal();
  begin();
  auto *title = caption("FLOWCHARTS", FOREGROUND, 21, true);
  title->resize(PAD, 16, 180, 36);
  program_ = button(
      "Program   F7",
      [](Fl_Widget *, void *p)
      {
        static_cast<FlowWindow *>(p)->open(false);
      },
      this);
  processor_button_ = button(
      "Processor   F2",
      [](Fl_Widget *, void *p)
      {
        static_cast<FlowWindow *>(p)->open(true);
      },
      this);
  close_ = button(
      "Close   Esc",
      [](Fl_Widget *, void *p)
      {
        static_cast<FlowWindow *>(p)->hide();
      },
      this);
  status_ = caption("", ACCENT, 14, true);
  canvas_ = new FlowCanvas(*this);
  canvas_->tooltip(
      "Select a block. Use Up and Down to read in order or follow the paths on the right.");
  scroll_ = new Fl_Scrollbar(0, 0, 1, 1);
  scroll_->callback(
      [](Fl_Widget *, void *p)
      {
        static_cast<FlowWindow *>(p)->canvas_->redraw();
      },
      this);
  selection_ = caption("", ACCENT, 14, true);
  description_ = caption("", FOREGROUND, 15);
  description_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_TOP | FL_ALIGN_WRAP |
                      FL_ALIGN_CLIP);
  paper_ = new Fl_Box(FL_FLAT_BOX, 0, 0, 1, 1, nullptr);
  paper_->color(EDITOR);
  instructions_ = new Fl_Text_Display(0, 0, 1, 1);
  instructions_->buffer(&listing_);
  instructions_->box(FL_FLAT_BOX);
  instructions_->color(EDITOR);
  instructions_->textcolor(FOREGROUND);
  instructions_->selection_color(SELECTION);
  instructions_->textfont(FL_COURIER);
  instructions_->textsize(14);
  instructions_->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
  for (auto &item : routes_)
  {
    item = button(
        "",
        [](Fl_Widget *widget, void *p)
        {
          auto *self = static_cast<FlowWindow *>(p);
          self->follow(widget == self->routes_[0] ? 0 : 1);
        },
        this);
  }
  destinations_ = new Fl_Choice(0, 0, 1, 1);
  destinations_->when(FL_WHEN_CHANGED | FL_WHEN_NOT_CHANGED);
  destinations_->callback(
      [](Fl_Widget *widget, void *p)
      {
        static_cast<FlowWindow *>(p)->follow(static_cast<Fl_Choice *>(widget)->value());
      },
      this);
  back_ = button(
      "Back",
      [](Fl_Widget *, void *p)
      {
        static_cast<FlowWindow *>(p)->go_back();
      },
      this);
  source_ = button(
      "",
      [](Fl_Widget *, void *p)
      {
        static_cast<FlowWindow *>(p)->show_source();
      },
      this);
  guide_ = caption("", MUTED, 13);
  end();
  int screen_x, screen_y, width, height;
  Fl::screen_work_area(screen_x, screen_y, width, height, 0);
  const int initial_width = std::min(w(), width - 36);
  const int initial_height = std::min(h(), height - 60);
  resize(screen_x + (width - initial_width) / 2,
         screen_y + (height - initial_height) / 2,
         initial_width,
         initial_height);
}

FlowWindow::~FlowWindow()
{
  instructions_->buffer(nullptr);
}

void FlowWindow::open(bool processor)
{
  app_.pause(app_.running_ ? "Paused to inspect the flowchart / F5: Resume" : "");
  if (!processor)
  {
    // No stale fallback. Reveal the workbench if an assembly diagnostic needs attention.
    if (!app_.machine_.assembled || app_.retry_required_)
    {
      hide();
    }
    if (!app_.ensure_assembled())
    {
      return;
    }
  }
  processor_ = processor;
  lesson_ = processor ? processor_lesson() : program_lesson(app_.machine_);
  history_.clear();
  scroll_->value(0);
  selected_ = 0;
  status_->copy_label(lesson_.status.c_str());
  status_->labelcolor(lesson_.warning ? RED : ACCENT);
  guide_->label(
      processor
          ? "Select a stage or use Up / Down     ·     Enter follows a path     ·     Backspace goes back"
          : "Up / Down selects a block     ·     × counts visits     ·     Enter follows a path     ·     Backspace goes back");
  emphasize(program_, !processor);
  emphasize(processor_button_, processor);
  update_details();
  show();
  canvas_->take_focus();
}

void FlowWindow::resize(int x, int y, int width, int height)
{
  Fl_Double_Window::resize(x, y, width, height);
  layout();
}

void FlowWindow::layout()
{
  const int right_width = std::max(350, w() * 36 / 100);
  const int right = w() - PAD - right_width;
  const int bottom = h() - FOOTER;
  constexpr int GAP = 8;
  program_->resize(202, 17, 130, BUTTON_HEIGHT);
  processor_button_->resize(340, 17, 146, BUTTON_HEIGHT);
  close_->resize(w() - PAD - 119, 17, 119, BUTTON_HEIGHT);
  status_->resize(PAD, 59, w() - 2 * PAD, 30);
  canvas_->resize(PAD, TOP, right - 2 * PAD - 14, bottom - TOP);
  scroll_->resize(right - PAD - 14, TOP, 14, bottom - TOP);
  selection_->resize(right, TOP, right_width, 26);
  description_->labelsize(right_width < 395 ? 14 : 15);
  int text_width = right_width, text_height = 0;
  fl_font(description_->labelfont(), description_->labelsize());
  fl_measure(description_->label(), text_width, text_height, 0);
  description_->resize(right, TOP + 34, right_width, text_height + 4);
  const int paper_top = TOP + 48 + text_height;
  const int paper_height = bottom - paper_top - 2 * (BUTTON_HEIGHT + GAP);
  paper_->resize(right, paper_top, right_width, paper_height);
  instructions_->resize(right + GAP,
                        paper_top + GAP,
                        right_width - 2 * GAP,
                        paper_height - 2 * GAP);
  for (int i = 0; i < 2; ++i)
  {
    const int width = routes_[1]->visible() ? (right_width - GAP) / 2 : right_width;
    routes_[i]->resize(right + i * (width + GAP),
                       bottom - 2 * BUTTON_HEIGHT - GAP,
                       width,
                       BUTTON_HEIGHT);
  }
  destinations_->resize(right, bottom - 2 * BUTTON_HEIGHT - GAP, right_width, BUTTON_HEIGHT);
  back_->resize(right, bottom - BUTTON_HEIGHT, 90, BUTTON_HEIGHT);
  source_->resize(right + 90 + GAP, bottom - BUTTON_HEIGHT, right_width - 90 - GAP, BUTTON_HEIGHT);
  guide_->resize(PAD, bottom + 4, w() - 2 * PAD, FOOTER - 8);
  canvas_->fit(true);
}

void FlowWindow::select(int index)
{
  if (index < 0 || index >= static_cast<int>(lesson_.nodes.size()) || index == selected_)
  {
    return;
  }
  if (history_.size() == CPU_MEMORY_SIZE)
  {
    history_.erase(history_.begin());
  }
  history_.push_back(selected_);
  selected_ = index;
  update_details();
}

void FlowWindow::follow(int route)
{
  if (lesson_.nodes.empty() || route < 0)
  {
    return;
  }
  const auto &routes = lesson_.nodes[selected_].routes;
  if (static_cast<size_t>(route) < routes.size())
  {
    select(routes[route].node);
    canvas_->take_focus();
  }
}

void FlowWindow::go_back()
{
  if (!history_.empty())
  {
    selected_ = history_.back();
    history_.pop_back();
    update_details();
    canvas_->take_focus();
  }
}

void FlowWindow::show_source()
{
  if (!processor_ && !lesson_.nodes.empty() && app_.machine_.assembled)
  {
    const auto line = lesson_.nodes[selected_].line;
    hide();
    app_.source_.unselect();
    app_.editor_->take_focus();
    app_.reveal_line(line);
  }
}

void FlowWindow::update_details()
{
  for (auto *item : routes_)
  {
    item->hide();
  }
  destinations_->hide();
  destinations_->clear();
  source_->hide();
  back_->deactivate();
  if (!history_.empty())
  {
    back_->activate();
  }
  if (lesson_.nodes.empty())
  {
    selection_->label("ASSEMBLY");
    description_->label(
        "Data bytes are not instructions. Add an instruction such as HALT and assemble again.");
    listing_.text("");
  }
  else
  {
    const auto &node = lesson_.nodes[selected_];
    const auto position =
        std::to_string(selected_ + 1) + " / " + std::to_string(lesson_.nodes.size());
    const auto heading =
        processor_ ? "STAGE   " + position : "BLOCK   " + position + "      ·      " + node.address;
    selection_->copy_label(heading.c_str());
    description_->copy_label(node.explanation.c_str());
    listing_.text(node.example.c_str());
    instructions_->scroll(0, 0);
    if (!processor_)
    {
      source_->copy_label(("Go to source line " + std::to_string(node.line)).c_str());
      source_->show();
    }
    for (size_t index = 0; index < node.routes.size(); ++index)
    {
      const auto &route = node.routes[index];
      const auto text = route.label + "   ·   " + route.destination;
      if (node.routes.size() > 2)
      {
        destinations_->add(text.c_str(),
                           0,
                           nullptr,
                           nullptr,
                           route.node < 0 ? FL_MENU_INACTIVE : 0);
        destinations_->show();
      }
      else
      {
        auto *item = routes_[index];
        item->copy_label(text.c_str());
        item->show();
        if (route.node >= 0)
        {
          item->activate();
        }
        else
        {
          item->deactivate();
        }
        emphasize(item, index == 0 && route.node >= 0);
      }
    }
    if (destinations_->visible())
    {
      destinations_->value(0);
    }
  }
  layout();
  redraw();
}

int FlowWindow::handle(int event)
{
  if (event == FL_KEYDOWN && !(Fl::event_state() & (FL_CTRL | FL_ALT | FL_META | FL_SHIFT)))
  {
    switch (Fl::event_key())
    {
      case FL_Escape:
        hide();
        return 1;
      case FL_F + 2:
        open(true);
        return 1;
      case FL_F + 7:
        open(false);
        return 1;
      case FL_BackSpace:
        go_back();
        return 1;
      case FL_Up:
      case FL_Down:
      case FL_Home:
      case FL_End:
      case FL_Enter:
      case FL_KP_Enter:
        if (Fl::focus() == canvas_)
        {
          const int key = Fl::event_key();
          if (key == FL_Enter || key == FL_KP_Enter)
          {
            follow(0);
          }
          else if (key == FL_Home || key == FL_End)
          {
            select(key == FL_Home ? 0 : static_cast<int>(lesson_.nodes.size()) - 1);
          }
          else
          {
            select(selected_ + (key == FL_Up ? -1 : 1));
          }
          return 1;
        }
        break;
    }
  }
  return Fl_Double_Window::handle(event);
}
}
