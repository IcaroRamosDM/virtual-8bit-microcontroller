#include "flow_graph.h"

#include <string.h>

static FlowExit exit_kind(uint8_t opcode)
{
  switch (opcode)
  {
    case OPCODE_JUMP_IF_ZERO:
    case OPCODE_JUMP_IF_NOT_ZERO:
    case OPCODE_JUMP_IF_CARRY:
      return FLOW_IF;
    case OPCODE_JUMP:
      return FLOW_JUMP;
    case OPCODE_CALL:
      return FLOW_CALL;
    case OPCODE_RETURN:
      return FLOW_RETURN;
    case OPCODE_HALT:
      return FLOW_HALT;
    default:
      return FLOW_NEXT;
  }
}

static unsigned instruction_size(uint8_t opcode)
{
  switch (opcode)
  {
    case OPCODE_LOAD_IMMEDIATE_A:
    case OPCODE_LOAD_IMMEDIATE_B:
    case OPCODE_LOAD_A_FROM_MEMORY:
    case OPCODE_STORE_A_TO_MEMORY:
    case OPCODE_JUMP:
    case OPCODE_JUMP_IF_ZERO:
    case OPCODE_JUMP_IF_NOT_ZERO:
    case OPCODE_JUMP_IF_CARRY:
    case OPCODE_CALL:
      return 2;
    default:
      return 1;
  }
}

static bool split_blocks(FlowGraph *graph, const AssemblyImage *image, bool target[CPU_MEMORY_SIZE])
{
  // Discover all targets first, including backward jumps into straight-line code.
  for (size_t pc = 0; pc < image->byte_count; ++pc)
  {
    if (!image->instruction_start[pc])
    {
      continue;
    }
    const uint8_t opcode = image->bytes[pc];
    const unsigned size = instruction_size(opcode);
    if (!instruction_set_find_by_opcode(opcode) || size > image->byte_count - pc ||
        (size > 1 && image->instruction_start[pc + 1]))
    {
      return false;
    }
    const FlowExit exit = exit_kind(opcode);
    if (exit == FLOW_IF || exit == FLOW_JUMP || exit == FLOW_CALL)
    {
      target[image->bytes[pc + 1]] = true;
    }
  }

  // Keep long stretches of arithmetic visible as a sequence of smaller groups.
  enum
  {
    MAX_GROUP_INSTRUCTIONS = 7
  };
  unsigned group_size = 0;
  FlowBlock *block = NULL;
  for (size_t pc = 0; pc < image->byte_count; ++pc)
  {
    if (!image->instruction_start[pc])
    {
      continue;
    }
    if (!block || block->exit != FLOW_NEXT || pc != block->next || target[pc] ||
        group_size == MAX_GROUP_INSTRUCTIONS)
    {
      block = &graph->blocks[graph->count++];
      block->start = (uint8_t)pc;
      group_size = 0;
    }
    ++group_size;
    graph->owner[pc] = (int)graph->count - 1;
    const uint8_t opcode = image->bytes[pc];
    block->last = (uint8_t)pc;
    block->next = (uint8_t)(pc + instruction_size(opcode));
    block->exit = exit_kind(opcode);
    if (block->exit == FLOW_IF || block->exit == FLOW_JUMP || block->exit == FLOW_CALL)
    {
      block->target = image->bytes[pc + 1];
    }
  }
  return true;
}

static bool test_condition(const Cpu *cpu, uint8_t opcode)
{
  switch (opcode)
  {
    case OPCODE_JUMP_IF_ZERO:
      return cpu->zero_flag;
    case OPCODE_JUMP_IF_NOT_ZERO:
      return !cpu->zero_flag;
    default:
      return cpu->carry_flag;
  }
}

static FlowSnapshot snapshot(const Cpu *cpu)
{
  return (FlowSnapshot){.a = cpu->register_a,
                        .b = cpu->register_b,
                        .sp = cpu->stack_pointer,
                        .zero = cpu->zero_flag,
                        .carry = cpu->carry_flag};
}

static FlowStop preview(FlowGraph *graph, const AssemblyImage *image, Cpu *cpu, unsigned limit)
{
  for (unsigned step = 0; step < limit; ++step)
  {
    const uint8_t pc = cpu->program_counter;
    graph->stopped_at = pc;
    if (graph->owner[pc] < 0)
    {
      return FLOW_STOP_UNMAPPED;
    }
    const uint8_t opcode = image->bytes[pc];
    // A store can rewrite the program. Never attribute changed bytes to the original source.
    if (memcmp(cpu->memory + pc, image->bytes + pc, instruction_size(opcode)) != 0)
    {
      return FLOW_STOP_MODIFIED;
    }

    FlowBlock *block = &graph->blocks[graph->owner[pc]];
    if (pc == block->start)
    {
      if (!block->visits)
      {
        block->first_entry = snapshot(cpu);
      }
      ++block->visits;
    }
    if (pc == block->last && block->exit == FLOW_IF)
    {
      // Even if both paths meet at the next instruction, distinguish the flag test.
      if (test_condition(cpu, opcode))
      {
        ++block->taken;
      }
      else
      {
        ++block->skipped;
      }
    }
    const CpuStepResult result = cpu_step(cpu);
    if (pc == block->last && block->visits == 1 &&
        (result == CPU_STEP_OK || result == CPU_STEP_HALTED))
    {
      block->first_exit = snapshot(cpu);
      block->completed = true;
    }
    switch (result)
    {
      case CPU_STEP_HALTED:
        return FLOW_STOP_HALTED;
      case CPU_STEP_STACK_OVERFLOW:
        return FLOW_STOP_OVERFLOW;
      case CPU_STEP_STACK_UNDERFLOW:
        return FLOW_STOP_UNDERFLOW;
      case CPU_STEP_INVALID_OPCODE:
        return FLOW_STOP_INVALID;
      case CPU_STEP_OK:
        if (opcode == OPCODE_RETURN)
        {
          block->returns_to[cpu->program_counter] = true;
        }
        break;
    }
  }
  graph->stopped_at = cpu->program_counter;
  return FLOW_STOP_LIMIT;
}

static bool map_and_preview(FlowGraph *graph,
                            const AssemblyImage *image,
                            uint8_t input,
                            unsigned limit,
                            bool target[CPU_MEMORY_SIZE])
{
  memset(graph, 0, sizeof *graph);
  for (size_t pc = 0; pc < CPU_MEMORY_SIZE; ++pc)
  {
    graph->owner[pc] = -1;
  }
  if (!image || image->byte_count > CPU_PROGRAM_MEMORY_SIZE || !split_blocks(graph, image, target))
  {
    return false;
  }

  Cpu cpu = {0};
  cpu_reset(&cpu);
  if (!cpu_load_program(&cpu, image->bytes, image->byte_count))
  {
    return false;
  }
  cpu_set_input_port(&cpu, input);
  graph->input = input;
  graph->stop = preview(graph, image, &cpu, limit);
  graph->cycles = (unsigned)cpu.cycle_count;
  graph->output = cpu_get_output_port(&cpu);
  return true;
}

bool flow_build(FlowGraph *graph, const AssemblyImage *image, uint8_t input, unsigned limit)
{
  bool target[CPU_MEMORY_SIZE] = {false};
  if (!graph || !map_and_preview(graph, image, input, limit, target))
  {
    return false;
  }

  // The shared stack lets PUSH supply RET with an address inside a group.
  // A second pass is necessary only for such targets. Changing group boundaries
  // cannot change the deterministic CPU path, so one extra pass is sufficient.
  bool regroup = false;
  for (size_t index = 0; index < graph->count; ++index)
  {
    const FlowBlock *block = &graph->blocks[index];
    if (block->exit != FLOW_RETURN)
    {
      continue;
    }
    for (unsigned pc = 0; pc < CPU_MEMORY_SIZE; ++pc)
    {
      const int owner = graph->owner[pc];
      if (block->returns_to[pc] && owner >= 0 && graph->blocks[owner].start != pc)
      {
        target[pc] = true;
        regroup = true;
      }
    }
  }
  return !regroup || map_and_preview(graph, image, input, limit, target);
}
