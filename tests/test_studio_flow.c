#include "flow_graph.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

enum
{
  TEST_LIMIT = 1000,
  WORD_BITS = 8
};

static void build(FlowGraph *graph, const char *source, uint8_t input)
{
  AssemblyImage image = {0};
  const bool assembled = assembly_compile(source, &image, (AssemblerDiagnostics){0});
  assert(assembled);
  const bool mapped = flow_build(graph, &image, input, TEST_LIMIT);
  assert(mapped);
}

static void test_conditional_paths(void)
{
  const char *branch = "LDA 0xEE\nJZ zero\nHALT\nzero:\nHALT\n";
  FlowGraph graph;
  build(&graph, branch, 0);
  const FlowBlock *entry = &graph.blocks[0];
  assert(graph.count == 3 && entry->exit == FLOW_IF);
  assert(entry->taken == 1 && entry->skipped == 0);
  assert(graph.blocks[graph.owner[entry->target]].visits == 1);
  assert(graph.blocks[graph.owner[entry->next]].visits == 0);

  build(&graph, branch, 1);
  assert(entry->taken == 0 && entry->skipped == 1);
  assert(graph.blocks[graph.owner[entry->target]].visits == 0);
  assert(graph.blocks[graph.owner[entry->next]].visits == 1);

  build(&graph, "LDI A, 0\nLDI B, 1\nCMP A, B\nJC end\nend:\nHALT\n", 0);
  assert(entry->next == entry->target && entry->taken == 1 && !entry->skipped);
  build(&graph, "NOP\nloop:\nNOP\nLDI A, 1\nJNZ loop\n", 0);
  assert(graph.count == 2 && graph.owner[1] == 1);
  assert(graph.stop == FLOW_STOP_LIMIT && graph.cycles == TEST_LIMIT);
  assert(graph.blocks[1].target == 1 && graph.blocks[1].taken > 1);
}

static void test_calls(void)
{
  FlowGraph graph;
  build(&graph, "CALL sub\nCALL sub\nHALT\nsub:\nRET\n", 0);
  const FlowBlock *first = &graph.blocks[0];
  const FlowBlock *second = &graph.blocks[1];
  const FlowBlock *sub = &graph.blocks[3];
  assert(graph.count == 4 && graph.stop == FLOW_STOP_HALTED);
  assert(first->exit == FLOW_CALL && first->target == sub->start);
  assert(sub->exit == FLOW_RETURN && sub->visits == 2);
  assert(sub->returns_to[first->next] && sub->returns_to[second->next]);
  assert(sub->completed && sub->first_entry.sp == CPU_STACK_HIGH_ADDRESS);
  assert(sub->first_exit.sp == CPU_STACK_EMPTY_POINTER);

  // PUSH above RET bypasses the NOP at 0x04. The target at 0x05 must
  // have its own node, even though no jump instruction names that address.
  build(&graph, "LDI A, 5\nPUSH A\nRET\nNOP\nHALT\n", 0);
  assert(graph.count == 3 && graph.stop == FLOW_STOP_HALTED);
  assert(graph.blocks[0].returns_to[5] && !graph.blocks[1].visits);
  assert(graph.blocks[2].start == 5 && graph.blocks[2].visits == 1);

  build(&graph, "RET\n", 0);
  assert(graph.stop == FLOW_STOP_UNDERFLOW && !first->returns_to[0]);
  build(&graph, "again:\nCALL again\n", 0);
  assert(graph.stop == FLOW_STOP_OVERFLOW && graph.cycles == CPU_STACK_CAPACITY + 1);

  build(&graph, "HALT\nRET\n", 0);
  assert(first->exit == FLOW_HALT && !second->visits && !second->returns_to[0]);
}

static void test_unmapped(void)
{
  FlowGraph graph;
  build(&graph, "NOP\n.BYTE 1\nHALT\n", 0);
  assert(graph.count == 2 && graph.owner[1] < 0 && graph.stop == FLOW_STOP_UNMAPPED);
  assert(graph.stopped_at == 1 && graph.cycles == 1);
  build(&graph, "JMP 1\nHALT\n", 0);
  assert(graph.owner[1] < 0 && graph.stop == FLOW_STOP_UNMAPPED);
  build(&graph, "JMP 0xFF\n", 0);
  assert(graph.stop == FLOW_STOP_UNMAPPED && graph.stopped_at == UINT8_MAX);
  build(&graph, ".BYTE 1\n", 0);
  assert(!graph.count && graph.stop == FLOW_STOP_UNMAPPED);
  build(&graph, "LDI A, 0\nSTA 4\nHALT\n", 0);
  assert(graph.stop == FLOW_STOP_MODIFIED && graph.stopped_at == 4 && graph.cycles == 2);
  build(&graph, "LDI A, 0\nSTA 5\nJMP 6\nHALT\n", 0);
  assert(graph.stop == FLOW_STOP_MODIFIED && graph.stopped_at == 4);
}

static void test_bounds(void)
{
  FlowGraph graph;
  AssemblyImage image = {0};
  image.byte_count = CPU_PROGRAM_MEMORY_SIZE;
  for (size_t pc = 0; pc < image.byte_count; ++pc)
  {
    image.bytes[pc] = OPCODE_HALT;
    image.instruction_start[pc] = true;
  }
  bool valid = flow_build(&graph, &image, 0, TEST_LIMIT);
  assert(valid && graph.count == CPU_PROGRAM_MEMORY_SIZE);
  assert(graph.owner[CPU_PROGRAM_MEMORY_SIZE - 1] == CPU_PROGRAM_MEMORY_SIZE - 1);
  memset(image.bytes, OPCODE_NOP, sizeof image.bytes);
  valid = flow_build(&graph, &image, 0, TEST_LIMIT);
  assert(valid && graph.count > 1 && graph.stop == FLOW_STOP_UNMAPPED);
  assert(graph.cycles == CPU_PROGRAM_MEMORY_SIZE && graph.stopped_at == CPU_PROGRAM_MEMORY_SIZE);
  image.bytes[image.byte_count - 1] = OPCODE_CALL;
  valid = flow_build(&graph, &image, 0, TEST_LIMIT);
  assert(!valid);
  ++image.byte_count;
  valid = flow_build(&graph, &image, 0, TEST_LIMIT);
  assert(!valid);
  valid = flow_build(&graph, NULL, 0, TEST_LIMIT);
  assert(!valid);
}

static void test_popcount(void)
{
  FILE *file = fopen("programs/popcount.asm", "r");
  assert(file);
  char source[ASSEMBLY_SOURCE_CAPACITY + 1] = {0};
  const size_t length = fread(source, 1, ASSEMBLY_SOURCE_CAPACITY, file);
  const int closed = fclose(file);
  assert(length && length < ASSEMBLY_SOURCE_CAPACITY && !closed);

  FlowGraph graph;
  for (unsigned input = 0; input <= UINT8_MAX; ++input)
  {
    unsigned bits = 0;
    for (unsigned n = input; n; n >>= 1)
    {
      bits += n & 1U;
    }
    build(&graph, source, (uint8_t)input);
    assert(graph.stop == FLOW_STOP_HALTED && graph.output == bits);
    assert(graph.cycles == 114 + 3 * bits);
    assert(graph.count == 7);
    assert(graph.blocks[0].completed && graph.blocks[0].first_exit.a == WORD_BITS);
    assert(graph.blocks[0].first_entry.a == 0 && graph.blocks[0].first_exit.b == 1);
    const FlowBlock *call = &graph.blocks[1];
    const FlowBlock *loop = &graph.blocks[2];
    const FlowBlock *low_bit = &graph.blocks[graph.owner[call->target]];
    const FlowBlock *end = &graph.blocks[graph.count - 1];
    assert(call->exit == FLOW_CALL && call->visits == WORD_BITS);
    assert(loop->taken == WORD_BITS - 1 && loop->skipped == 1);
    assert(low_bit->taken == WORD_BITS - bits && low_bit->skipped == bits);
    assert(end->returns_to[call->next] && end->visits == WORD_BITS);
  }
}

int main(void)
{
  test_conditional_paths();
  test_calls();
  test_unmapped();
  test_bounds();
  test_popcount();
  puts("Flow graph: branches, loops, stack, modified code, data, bounds and 256 inputs passed.");
  return 0;
}
