#include "flow_window.h"
#include "theme.h"

#include <FL/Fl.H>
#include <FL/fl_draw.H>
#include <algorithm>

namespace vm8
{
namespace
{
constexpr int CARD = 60;
constexpr int PAD = 10;
constexpr int MAX_STRIDE = 102;
constexpr int MIN_STRIDE = CARD + 22;

void draw_caption(const std::string &text,
                  int x,
                  int baseline,
                  int width,
                  Fl_Color color,
                  Fl_Font font,
                  int size)
{
  if (width <= 0)
  {
    return;
  }
  fl_color(color);
  fl_font(font, size);
  fl_push_clip(x, baseline - size - 3, width, size + 9);
  if (fl_width(text.c_str()) <= width)
  {
    fl_draw(text.c_str(), x, baseline);
  }
  else
  {
    // Avoid breaking a UTF-8 code point in a long label or source line.
    int count = 0;
    const int limit = static_cast<int>(text.size());
    while (count < limit)
    {
      const int next = std::min(limit, count + std::max(1, fl_utf8len(text[count])));
      if (fl_width(text.c_str(), next) + fl_width("…") > width)
      {
        break;
      }
      count = next;
    }
    fl_draw((text.substr(0, count) + "…").c_str(), x, baseline);
  }
  fl_pop_clip();
}

void arrowhead(int x, int y, int direction)
{
  constexpr int LENGTH = 7, HALF = 4;
  if (!direction)
  {
    fl_polygon(x, y, x - HALF, y - LENGTH, x + HALF, y - LENGTH);
  }
  else
  {
    fl_polygon(x, y, x - direction * LENGTH, y - HALF, x - direction * LENGTH, y + HALF);
  }
}

Fl_Color exit_color(FlowExit exit)
{
  switch (exit)
  {
    case FLOW_IF:
      return YELLOW;
    case FLOW_CALL:
    case FLOW_RETURN:
      return BLUE;
    case FLOW_HALT:
      return RED;
    default:
      return ACCENT;
  }
}
}

FlowCanvas::FlowCanvas(FlowWindow &parent) : Fl_Widget(0, 0, 1, 1), parent_(parent)
{
}

int FlowCanvas::top(int index) const
{
  return origin_ + index * stride_ - parent_.scroll_->value();
}

void FlowCanvas::fit(bool reveal)
{
  const int count = static_cast<int>(parent_.lesson_.nodes.size());
  stride_ =
      std::clamp((h() - 2 * PAD + MIN_STRIDE - CARD) / std::max(1, count), MIN_STRIDE, MAX_STRIDE);
  margin_ = std::clamp((w() - 280) / 3, 70, 132);
  const int total = count ? (count - 1) * stride_ + CARD + 2 * PAD : 0;
  origin_ = y() + PAD + std::max(0, (h() - total) / 2);
  int value = parent_.scroll_->value();
  if (reveal)
  {
    const int start = parent_.selected_ * stride_;
    value = std::max(std::min(value, start), start + CARD + 2 * PAD - h());
  }
  parent_.scroll_->value(std::clamp(value, 0, std::max(0, total - h())),
                         h(),
                         0,
                         std::max(total, h()));
  parent_.scroll_->linesize(stride_);
  if (total > h())
  {
    parent_.scroll_->show();
  }
  else
  {
    parent_.scroll_->hide();
  }
  redraw();
}

void FlowCanvas::draw_route(int index, const Route &route, int lane, bool inline_edge) const
{
  const auto &node = parent_.lesson_.nodes[index];
  const int destination = route.node;
  const int mid = x() + w() / 2;
  const int start = top(index);
  const int end = top(destination);
  const Fl_Color color = node.exit == FLOW_IF                                 ? YELLOW
                         : node.exit == FLOW_CALL || node.exit == FLOW_RETURN ? BLUE
                         : index == parent_.selected_                         ? ACCENT
                                                                              : MUTED;

  if (inline_edge)
  {
    fl_color(color);
    fl_rectf(mid - 1, start + CARD, 2, stride_ - CARD - 5);
    arrowhead(mid, end - 1, 0);
    if (route.label != "Next")
    {
      draw_caption(route.label,
                   mid + 10,
                   start + (stride_ + CARD) / 2 + 4,
                   66,
                   color,
                   FL_HELVETICA_BOLD,
                   12);
    }
    return;
  }

  // Ports on opposite sides separate forward calls from backward returns.
  // Independent vertical lanes keep nested jumps readable.
  const int dir = destination > index ? 1 : -1;
  const int edge = dir > 0 ? x() + w() - margin_ : x() + margin_;
  const int lane_width = std::clamp((margin_ - 59) / 2, 4, 14);
  const int rail = edge + dir * (margin_ - 4 - (lane % 3) * lane_width);
  const int from = start + CARD / 2 + 12;
  const int to = end + CARD / 2 - 12;
  fl_color(color);
  fl_line_style(FL_SOLID, 2);
  fl_line(edge, from, rail, from, rail, to);
  fl_line(rail, to, edge + dir * 5, to);
  fl_line_style(0);
  arrowhead(edge + dir, to, -dir);
  fl_font(FL_HELVETICA_BOLD, 12);
  const int label_width = static_cast<int>(fl_width(route.label.c_str())) + 2;
  draw_caption(route.label,
               dir > 0 ? edge + 5 : edge - label_width - 5,
               from - 6,
               label_width,
               color,
               FL_HELVETICA_BOLD,
               12);
}

void FlowCanvas::draw_node(int index) const
{
  const auto &node = parent_.lesson_.nodes[index];
  const int left = x() + margin_;
  const int width = w() - 2 * margin_;
  const int start = top(index);
  const bool active = index == parent_.selected_;
  const Fl_Color ink = exit_color(node.exit);
  fl_color(active ? EXECUTING : PANEL);
  fl_rounded_rectf(left, start, width, CARD, 9);
  if (active)
  {
    fl_color(ACCENT);
    fl_rounded_rect(left, start, width, CARD, 9);
  }

  // Shape, mnemonic and color all identify the end of a basic block.
  const int cx = left + 32;
  const int cy = start + 20;
  fl_color(ink);
  if (node.exit == FLOW_IF)
  {
    fl_polygon(cx, cy - 7, cx + 7, cy, cx, cy + 7, cx - 7, cy);
  }
  else if (node.exit == FLOW_HALT)
  {
    fl_rectf(cx - 5, cy - 5, 11, 11);
  }
  else if (node.exit == FLOW_CALL || node.exit == FLOW_RETURN)
  {
    const int sign = node.exit == FLOW_CALL ? 1 : -1;
    fl_rectf(cx - 7, cy - 1, 14, 2);
    arrowhead(cx + 8 * sign, cy, sign);
  }
  else
  {
    fl_pie(cx - 5, cy - 5, 11, 11, 0, 360);
  }
  draw_caption(node.address,
               left + (node.address.size() > 2 ? 14 : 22),
               start + 46,
               49,
               ink,
               FL_COURIER_BOLD,
               13);
  const bool compact = width < 344;
  const int text = left + (compact ? 59 : 69);
  fl_font(FL_COURIER_BOLD, 13);
  const int count_width =
      node.count.empty() ? 0 : static_cast<int>(fl_width(node.count.c_str())) + 14;
  std::string title = node.title;
  if (compact && !node.count.empty())
  {
    if (node.exit == FLOW_CALL)
    {
      title = "CALL   ·   Enter";
    }
    else if (node.exit == FLOW_RETURN)
    {
      title = "RET   ·   Return";
    }
    else if (node.exit == FLOW_HALT)
    {
      title = "HALT   ·   Stop";
    }
    else if (node.exit == FLOW_JUMP)
    {
      title = "JMP   ·   Jump";
    }
  }
  draw_caption(title,
               text,
               start + 24,
               left + width - text - 9 - count_width,
               FOREGROUND,
               FL_HELVETICA_BOLD,
               compact ? 14 : 15);
  draw_caption(node.summary,
               text,
               start + 45,
               left + width - text - 9,
               active ? FOREGROUND : MUTED,
               FL_HELVETICA,
               13);
  if (!node.count.empty())
  {
    draw_caption(node.count,
                 left + width - count_width,
                 start + 24,
                 count_width - 4,
                 node.count == "0×" ? MUTED : ACCENT,
                 FL_COURIER_BOLD,
                 13);
  }
}

void FlowCanvas::draw()
{
  fl_push_clip(x(), y(), w(), h());
  fl_color(EDITOR);
  fl_rectf(x(), y(), w(), h());
  const int count = static_cast<int>(parent_.lesson_.nodes.size());
  if (!count)
  {
    draw_caption("No instructions to draw", x() + 28, y() + 48, w() - 56, MUTED, FL_HELVETICA, 16);
  }
  for (int index = 0; index < count; ++index)
  {
    const auto &routes = parent_.lesson_.nodes[index].routes;
    for (size_t n = 0; n < routes.size(); ++n)
    {
      const auto &route = routes[n];
      const bool inline_edge = route.node == index + 1 && n + 1 == routes.size();
      // Large graphs show local paths around the selected node. Every
      // destination remains available from the inspector, including RET.
      if (route.node >= 0 && (inline_edge || (count <= 10 && routes.size() <= 2) ||
                              (index == parent_.selected_ && n < 2)))
      {
        draw_route(index, route, index, inline_edge);
      }
    }
  }
  for (int index = 0; index < count; ++index)
  {
    if (top(index) + CARD >= y() && top(index) < y() + h())
    {
      draw_node(index);
    }
  }
  fl_pop_clip();
}

int FlowCanvas::handle(int event)
{
  switch (event)
  {
    case FL_PUSH:
    {
      const int position = Fl::event_y() - top(0);
      const int column = Fl::event_x() - x();
      if (position >= 0 && position % stride_ < CARD && column >= margin_ &&
          column <= w() - margin_)
      {
        parent_.select(position / stride_);
        take_focus();
      }
      return 1;
    }
    case FL_MOUSEWHEEL:
      if (parent_.scroll_->visible())
      {
        return parent_.scroll_->handle(event);
      }
      return 1;
    case FL_FOCUS:
    case FL_UNFOCUS:
      return 1;
    default:
      return Fl_Widget::handle(event);
  }
}
}
