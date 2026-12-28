#include "flow_lesson.h"

namespace vm8
{
FlowLesson processor_lesson()
{
  FlowLesson lesson;
  lesson.status = "One VM8 instruction per cycle. Follow the arrows from reset or select a stage.";
  const auto stage = [&lesson](const char *title,
                               const char *summary,
                               const char *explanation,
                               const char *example)
  {
    LessonNode node;
    node.address = "0" + std::to_string(lesson.nodes.size() + 1);
    node.title = title;
    node.summary = summary;
    node.explanation = explanation;
    node.example = example;
    lesson.nodes.push_back(node);
  };
  stage("Reset the CPU",
        "Start at address 0x00",
        "The program counter (PC) tells the CPU where to read. Reset clears the registers, "
        "flags, ports and cycle count. Studio then loads your bytes and applies the input.",
        R"EXAMPLE(TRY THIS PROGRAM

LDI A, 0xFF
LDI B, 1
ADD A, B
JZ send
HALT
send:
STA 0xEF
HALT

Use Step and compare the PC with each address. The first HALT will be skipped.)EXAMPLE");
  stage("Fetch the opcode",
        "Read the byte at PC",
        "Read one byte, move PC forward and count one attempted instruction. The opcode "
        "selects the operation. An invalid opcode stops the CPU.",
        R"EXAMPLE(ADDRESS   BYTES      OPERATION

0x00      10 FF      LDI A, 0xFF
0x02      11 01      LDI B, 1
0x04      20         ADD A, B
0x05      30 08      JZ send
0x07      01         HALT
0x08      41 EF      STA 0xEF
0x0A      01         HALT

At 0x00 the CPU fetches 0x10. PC now points to the value 0xFF.)EXAMPLE");
  stage("Decode and read",
        "One byte or two?",
        "Some operations need another byte. LDI reads a value. Jumps, CALL, LDA and STA read "
        "an address. PC moves past this byte even when a conditional jump is not taken.",
        R"EXAMPLE(LDI A, 0xFF

  0x00   10   opcode
  0x01   FF   value
  0x02        next PC

ADD A, B has no extra byte. It uses the values in registers A and B.

Both operations cost one simulated cycle each.)EXAMPLE");
  stage("Execute the operation",
        "ALU, memory and ports",
        "The arithmetic and logic unit (ALU) computes with 8-bit values. Loads read memory "
        "and stores write it. Some addresses connect to the outside of the simulated CPU.",
        R"EXAMPLE(ADD A, B

   A     1111 1111     255
 + B     0000 0001       1
       1 0000 0000     256

Only the low eight bits fit in A. B stays at 1.

ADDRESS MAP
00–ED   Program and data
EE      Input, read only
EF      Output latch
F0–FF   Shared stack)EXAMPLE");
  stage("Check the flags",
        "Z = zero    ·    C = carry or borrow",
        "The zero flag reports a zero result. Carry records addition overflow, subtraction "
        "borrow or a shifted-out bit. CMP sets flags without replacing the registers.",
        R"EXAMPLE(AFTER ADD A, B

A = 0x00     B = 0x01
Z = 1        C = 1

JZ follows the branch when Z = 1.
JNZ branches when Z = 0.
JC branches when C = 1.

Stores and jumps preserve both flags. LDI and LDA update only Z. AND, OR, XOR and NOT clear C.)EXAMPLE");
  stage("Choose the next PC",
        "Continue, jump, call or return",
        "Usually PC already points to the next instruction. A taken jump replaces it. CALL "
        "saves that next address before branching. RET takes the top byte of the stack as the "
        "new PC.",
        R"EXAMPLE(JZ send     at 0x05

Z = 1   to  0x08   STA 0xEF
Z = 0   to  0x07   HALT

Here Z is 1, so A is sent to OUT.

STACK
SP = 0x00 means empty. The first push writes at 0xFF. CALL and PUSH share 16 bytes. Balance each PUSH with POP before RET.)EXAMPLE");
  stage("Stop execution?",
        "HALT or a CPU fault",
        "If the CPU can continue, fetch the next opcode. Otherwise check why it stopped. "
        "These stages describe one instruction, not separate clock cycles.",
        R"EXAMPLE(NORMAL END

At 0x0A, HALT leaves PC at 0x0B.
Six instructions ran. OUT = 0x00.

STACK FAULTS
A seventeenth push overflows a full stack. A POP or RET on an empty stack underflows it. Both stop execution.)EXAMPLE");
  stage("Inspect the result",
        "OUT, PC and cycle count",
        "The halted CPU will not fetch another instruction. Reset restores the assembled "
        "image. To run a changed program, assemble it again.",
        R"EXAMPLE(EXPERIMENT

Change the first value from 0xFF to 0x01. Now A becomes 2 and Z clears. The jump is not taken. HALT at 0x07 runs instead.

The output still reads zero, but the store never ran. Use the trace and final PC to see the difference.)EXAMPLE");
  const int stop = static_cast<int>(lesson.nodes.size()) - 1;
  for (int index = 0; index < stop; ++index)
  {
    auto &node = lesson.nodes[index];
    if (index == stop - 1)
    {
      node.exit = FLOW_IF;
      node.routes.push_back({1, "No", "Fetch"});
      node.routes.push_back({stop, "Yes", "Inspect"});
    }
    else
    {
      node.routes.push_back({index + 1, "Next", lesson.nodes[index + 1].address});
    }
  }
  lesson.nodes.back().exit = FLOW_HALT;
  return lesson;
}
}
