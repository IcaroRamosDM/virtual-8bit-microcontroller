#pragma once

#include "cpu.h"

// Nonnegative values are input bytes, including 0x00. Shared with the Android snapshot.
enum
{
  OUTPUT_UNWRITTEN = -3,
  OUTPUT_MULTIPLE_INPUTS = -2,
  OUTPUT_NO_INPUT = -1
};

typedef struct OutputHistory
{
  int reads;
  int at_write;
} OutputHistory;

OutputHistory output_history_empty(void);
void output_history_observe(OutputHistory *history, const Cpu *cpu);
