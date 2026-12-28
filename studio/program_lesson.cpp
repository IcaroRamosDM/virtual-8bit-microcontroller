#include "flow_lesson.h"

#include <cstdio>
#include <sstream>

namespace vm8
{
namespace
{
std::string address(uint8_t value)
{
  char text[8];
  std::snprintf(text, sizeof text, "0x%02X", static_cast<unsigned>(value));
  return text;
}

std::string preview_status(const FlowGraph &graph)
{
  switch (graph.stop)
  {
    case FLOW_STOP_HALTED:
      return "HALT";
    case FLOW_STOP_LIMIT:
      return "Preview limit";
    case FLOW_STOP_UNMAPPED:
      return "Unmapped PC";
    case FLOW_STOP_MODIFIED:
      return "Modified code";
    case FLOW_STOP_OVERFLOW:
      return "Stack overflow";
    case FLOW_STOP_UNDERFLOW:
      return "Stack underflow";
    case FLOW_STOP_INVALID:
      return "Invalid opcode";
  }
  return "Stopped";
}

// The assembly map determines the instructions. Text only supplies their spelling.
std::vector<std::string> source_lines(const std::string &text)
{
  std::vector<std::string> lines(1);
  std::istringstream input(text);
  for (std::string line; std::getline(input, line);)
  {
    line = line.substr(0, line.find(';'));
    line.erase(0, line.find_first_not_of(" \t\r"));
    if (!line.empty())
    {
      line.erase(line.find_last_not_of(" \t\r") + 1);
    }
    lines.push_back(line);
  }
  return lines;
}

std::string label_before(const std::vector<std::string> &source, size_t line)
{
  while (line > 1)
  {
    const std::string &previous = source[--line];
    if (!previous.empty())
    {
      return previous.back() == ':' ? previous.substr(0, previous.size() - 1) : "";
    }
  }
  return "";
}

std::string operation(uint8_t opcode)
{
  switch (opcode)
  {
    case OPCODE_NOP:
      return "Continue without changing data.";
    case OPCODE_LOAD_IMMEDIATE_A:
    case OPCODE_LOAD_IMMEDIATE_B:
      return "Copy the next byte into the register.";
    case OPCODE_ADD_A_B:
      return "Add B to A. Keep the low eight bits.";
    case OPCODE_SUB_A_B:
      return "Subtract B from A. C marks a borrow.";
    case OPCODE_AND_A_B:
      return "Keep only bits set in both A and B.";
    case OPCODE_OR_A_B:
      return "Set each bit present in either register.";
    case OPCODE_XOR_A_B:
      return "Set bits where A and B differ.";
    case OPCODE_NOT_A:
      return "Flip every bit of A.";
    case OPCODE_SHIFT_LEFT_A:
      return "Shift A left. Save the high bit in C.";
    case OPCODE_SHIFT_RIGHT_A:
      return "Shift A right. Save the low bit in C.";
    case OPCODE_COMPARE_A_B:
      return "Compare A with B. Z means equal, C means A is smaller.";
    case OPCODE_LOAD_A_FROM_MEMORY:
      return "Read the addressed byte into A.";
    case OPCODE_STORE_A_TO_MEMORY:
      return "Store A at the specified address.";
    case OPCODE_PUSH_A:
      return "Put A on the shared stack.";
    case OPCODE_POP_A:
      return "Take the top byte into A.";
    case OPCODE_JUMP_IF_ZERO:
    case OPCODE_JUMP_IF_NOT_ZERO:
    case OPCODE_JUMP_IF_CARRY:
      return "Test a flag without changing it.";
    case OPCODE_JUMP:
      return "Replace PC with the target address.";
    case OPCODE_CALL:
      return "Push the next PC, then jump.";
    case OPCODE_RETURN:
      return "Pop a byte into PC.";
    case OPCODE_HALT:
      return "Stop the CPU.";
  }
  return "";
}

void list_instructions(LessonNode &node,
                       const FlowBlock &block,
                       const AssemblyImage &image,
                       const std::vector<std::string> &source)
{
  if (block.completed)
  {
    const auto &before = block.first_entry;
    const auto &after = block.first_exit;
    char values[160];
    std::snprintf(values,
                  sizeof values,
                  "FIRST VISIT   A    B   SP   Z  C\n"
                  "Before       %02X   %02X   %02X   %d  %d\n"
                  "After        %02X   %02X   %02X   %d  %d\n\n",
                  static_cast<unsigned>(before.a),
                  static_cast<unsigned>(before.b),
                  static_cast<unsigned>(before.sp),
                  before.zero,
                  before.carry,
                  static_cast<unsigned>(after.a),
                  static_cast<unsigned>(after.b),
                  static_cast<unsigned>(after.sp),
                  after.zero,
                  after.carry);
    node.example = values;
  }
  else if (!block.visits)
  {
    node.example = "Not entered with this input.\n\n";
  }
  node.example += "ADDRESS   LINE   SOURCE\n";
  for (unsigned pc = block.start; pc <= block.last; ++pc)
  {
    if (!image.instruction_start[pc])
    {
      continue;
    }
    const auto line = image.line_for_address[pc];
    const auto opcode = image.bytes[pc];
    std::string description = operation(opcode);
    if (opcode == OPCODE_LOAD_A_FROM_MEMORY && image.bytes[pc + 1] == CPU_INPUT_PORT_ADDRESS)
    {
      description = "Read IN (0xEE) into A.";
    }
    else if (opcode == OPCODE_STORE_A_TO_MEMORY && image.bytes[pc + 1] == CPU_OUTPUT_PORT_ADDRESS)
    {
      description = "Send A to OUT (0xEF).";
    }
    else if (opcode == OPCODE_STORE_A_TO_MEMORY && image.bytes[pc + 1] == CPU_INPUT_PORT_ADDRESS)
    {
      description = "IN is read only. This write is ignored.";
    }
    char prefix[48];
    std::snprintf(prefix, sizeof prefix, "\n0x%02X     %4zu    ", pc, line);
    node.example += prefix + source[line] + "\n" + description + "\n";
  }
}

void describe_exit(LessonNode &node, const FlowGraph &graph, const FlowBlock &block, uint8_t opcode)
{
  const auto route = [&](uint8_t target, const char *label)
  {
    const int index = graph.owner[target];
    node.routes.push_back({index, label, address(target)});
    if (index < 0)
    {
      node.explanation += " No mapped instruction at " + address(target) + ".";
    }
  };

  switch (block.exit)
  {
    case FLOW_IF:
    {
      const std::string flag = opcode == OPCODE_JUMP_IF_CARRY  ? "C = 1"
                               : opcode == OPCODE_JUMP_IF_ZERO ? "Z = 1"
                                                               : "Z = 0";
      node.title =
          std::string(instruction_set_find_by_opcode(opcode)->mnemonic) + "   ·   Is " + flag + "?";
      node.explanation = "If " + flag + ", jump to " + address(block.target) +
                         ". Otherwise continue at " + address(block.next) + ".";
      node.explanation += "\nYes: " + std::to_string(block.taken) +
                          "     No: " + std::to_string(block.skipped) + "     (this input)";
      route(block.target, "Yes");
      route(block.next, "No");
      break;
    }
    case FLOW_JUMP:
      node.title = block.target <= block.start ? "JMP   ·   Jump back" : "JMP   ·   Jump ahead";
      node.explanation = "Continue at " + address(block.target) + " regardless of the flags.";
      route(block.target, "Jump");
      break;
    case FLOW_CALL:
      node.title = "CALL   ·   Enter subroutine";
      node.explanation = "Save " + address(block.next) + " on the stack and jump to " +
                         address(block.target) +
                         ". A balanced RET takes you back to the saved address.";
      route(block.target, "Call");
      break;
    case FLOW_RETURN:
      node.title = "RET   ·   Return via stack";
      node.explanation =
          "The top stack byte becomes the next address. Only destinations reached in the preview are shown.";
      for (unsigned target = 0; target < CPU_MEMORY_SIZE; ++target)
      {
        if (block.returns_to[target])
        {
          route(static_cast<uint8_t>(target), "Return");
        }
      }
      break;
    case FLOW_HALT:
      node.title = "HALT   ·   Stop the CPU";
      node.explanation =
          "Finish the instructions in this block, then stop. There is no path from HALT to the bytes below.";
      break;
    case FLOW_NEXT:
      node.title = block.start ? "Continue in order" : "Start the program";
      node.explanation =
          "Read these instructions in order. PC then reaches " + address(block.next) + ".";
      route(block.next, "Next");
      break;
  }
}
}

FlowLesson program_lesson(const Machine &machine)
{
  FlowGraph graph;
  FlowLesson lesson;
  const AssemblyImage &image = machine.image;
  if (!machine.assembled ||
      !flow_build(&graph, &image, machine.cpu.input_port, RUN_INSTRUCTION_LIMIT) || !graph.count)
  {
    lesson.status = "No mapped instructions. Assemble a program with at least one instruction.";
    lesson.warning = true;
    return lesson;
  }

  lesson.warning = graph.stop != FLOW_STOP_HALTED;
  lesson.status = "Preview from reset     IN " + address(graph.input) + "     OUT " +
                  address(graph.output) + "     " + std::to_string(graph.cycles) +
                  (graph.cycles == 1 ? " cycle     " : " cycles     ") + preview_status(graph) +
                  " at " + address(graph.stopped_at);
  const auto source = source_lines(machine.source);
  for (size_t index = 0; index < graph.count; ++index)
  {
    const auto &block = graph.blocks[index];
    LessonNode node;
    node.address = address(block.start);
    node.exit = block.exit;
    node.line = image.line_for_address[block.start];
    node.count = std::to_string(block.visits) + "×";
    describe_exit(node, graph, block, image.bytes[block.last]);
    const auto label = label_before(source, node.line);
    node.summary = label.empty() ? source[node.line] : label;
    if (!label.empty() && block.exit == FLOW_NEXT)
    {
      node.title = label;
      node.summary = source[node.line];
    }
    if (block.exit == FLOW_HALT && block.start != block.last)
    {
      for (unsigned pc = block.start; pc < block.last; ++pc)
      {
        if (image.instruction_start[pc] && image.bytes[pc] == OPCODE_STORE_A_TO_MEMORY &&
            image.bytes[pc + 1] == CPU_OUTPUT_PORT_ADDRESS)
        {
          node.summary = "Write OUT before HALT";
        }
      }
    }
    if (block.exit == FLOW_IF)
    {
      node.summary = "Yes  " + address(block.target) + "      No  " + address(block.next);
    }
    list_instructions(node, block, image, source);
    lesson.nodes.push_back(node);
  }
  return lesson;
}

}
