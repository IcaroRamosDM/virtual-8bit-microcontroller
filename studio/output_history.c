#include "output_history.h"

OutputHistory output_history_empty(void)
{
  return (OutputHistory){.reads = OUTPUT_NO_INPUT, .at_write = OUTPUT_UNWRITTEN};
}

// Observe the live instruction immediately before cpu_step, including self-modified code.
// A value in the input field (or even on the port) need not have been read by the program.
void output_history_observe(OutputHistory *history, const Cpu *cpu)
{
  if (cpu->halted)
  {
    return;
  }
  const uint8_t pc = cpu->program_counter;
  const uint8_t opcode = cpu_read_memory(cpu, pc);
  if (opcode != OPCODE_LOAD_A_FROM_MEMORY && opcode != OPCODE_STORE_A_TO_MEMORY)
  {
    return;
  }
  const uint8_t address = cpu_read_memory(cpu, (uint8_t)(pc + 1));
  if (opcode == OPCODE_LOAD_A_FROM_MEMORY && address == CPU_INPUT_PORT_ADDRESS)
  {
    const uint8_t input = cpu_read_memory(cpu, address);
    if (history->reads == OUTPUT_NO_INPUT)
    {
      history->reads = input;
    }
    else if (history->reads != input)
    {
      history->reads = OUTPUT_MULTIPLE_INPUTS;
    }
  }
  else if (opcode == OPCODE_STORE_A_TO_MEMORY && address == CPU_OUTPUT_PORT_ADDRESS)
  {
    // Count even a write of zero or a repeated value. Never infer data dependencies
    // when multiple distinct inputs have been read since reset.
    history->at_write = history->reads;
  }
}
