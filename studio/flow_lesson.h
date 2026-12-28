#pragma once

#include "machine.h"
#include <vector>

extern "C"
{
#include "flow_graph.h"
}

namespace vm8
{
struct Route
{
  int node;
  std::string label;
  std::string destination;
};

struct LessonNode
{
  std::string address;
  std::string title;
  std::string summary;
  std::string count;
  std::string explanation;
  std::string example;
  std::vector<Route> routes;
  size_t line = 0;
  FlowExit exit = FLOW_NEXT;
};

struct FlowLesson
{
  std::string status;
  std::vector<LessonNode> nodes;
  bool warning = false;
};

FlowLesson processor_lesson();
FlowLesson program_lesson(const Machine &machine);
}
