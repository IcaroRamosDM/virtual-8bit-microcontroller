#pragma once

#include "assembly.h"

typedef enum FlowExit
{
  FLOW_NEXT,
  FLOW_IF,
  FLOW_JUMP,
  FLOW_CALL,
  FLOW_RETURN,
  FLOW_HALT
} FlowExit;

typedef enum FlowStop
{
  FLOW_STOP_HALTED,
  FLOW_STOP_UNMAPPED,
  FLOW_STOP_MODIFIED,
  FLOW_STOP_LIMIT,
  FLOW_STOP_OVERFLOW,
  FLOW_STOP_UNDERFLOW,
  FLOW_STOP_INVALID
} FlowStop;

typedef struct FlowSnapshot
{
  uint8_t a;
  uint8_t b;
  uint8_t sp;
  bool zero;
  bool carry;
} FlowSnapshot;

typedef struct FlowBlock
{
  uint8_t start;
  uint8_t last;
  uint8_t next;
  uint8_t target;
  FlowExit exit;
  unsigned visits;
  FlowSnapshot first_entry;
  FlowSnapshot first_exit;
  bool completed;
  unsigned taken;
  unsigned skipped;
  // A shared subroutine may return to several callers, or pop arbitrary stack data.
  bool returns_to[CPU_MEMORY_SIZE];
} FlowBlock;

typedef struct FlowGraph
{
  FlowBlock blocks[CPU_PROGRAM_MEMORY_SIZE];
  size_t count;
  // Only opcode addresses have an owner. Embedded data and operands are not nodes.
  int owner[CPU_MEMORY_SIZE];
  FlowStop stop;
  unsigned cycles;
  uint8_t stopped_at;
  uint8_t input;
  uint8_t output;
} FlowGraph;

// Analyze the assembler map. The execution overlay always starts on a private CPU.
bool flow_build(FlowGraph *graph, const AssemblyImage *image, uint8_t input, unsigned limit);
