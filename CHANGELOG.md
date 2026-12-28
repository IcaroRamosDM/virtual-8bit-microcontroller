# Changelog

## 1.2.0 - 2026-12-28

- Follow the processor from reset to the next instruction with F2. Open
  the assembled program with F7 to see branches, calls, returns, visits
  and the first register changes in each block.
- Track the input used when a program writes its output. Retain the previous
  result for inspection after a failed assembly and return to errors with F4.
- Start with the blue, violet and yellow palette. The classic palette is
  available under View.
- Include first-run instructions in English, Brazilian Portuguese and
  Spanish with the Debian package.

## 1.1.3 - 2026-12-27

- Debian revision 2 installs the first-run guide alongside the copyright
  notice. The application executable is unchanged from revision 1.
- Initialize Xft before applying the Linux theme and release font references
  before closing the display.
- Check the Popcount example against all 256 byte values, including the CPU
  state, output, memory and cycle count.

## 1.1.2 - 2026-12-20

- Protect source files during binary export. The CLI checks file identity and
  replaces output only after the complete binary has been written and closed.
- Enforce the editor's UTF-8 byte limit on paste and save. Reject isolated CR,
  empty programs and repeated numeric prefixes. Accept a leading UTF-8 BOM.
- Assemble from the focused editor using Ctrl+Enter or Ctrl+keypad Enter.
  Keep trace lines before the breakpoint notice and respect Trace during Step.
- Reuse syntax, image and memory displays during execution. Mark old CPU
  results as PREVIOUS until the edited source has been assembled.
- Include both system guides offline, with executable examples and an
  independently tested reference entry for each of the 23 instructions.

## 1.1.1 - 2026-11-02

- Preserve existing Assembly and bytecode files if saving their replacement fails.
- Reject embedded NUL bytes in Assembly files and monitor commands, and handle
  the 255-byte line limit consistently with LF, CRLF and end-of-file.
- Verify build downloads before caching them, clean temporary packaging files,
  and preserve an existing AppImage when a replacement cannot be completed.
- Embed the application icon in the Windows executable and in desktop windows.
- Identify Linux windows as VM8 Studio so desktop menus and taskbars can
  associate them with the installed launcher.
- Include a PNG icon alongside the SVG in Linux packages for desktop
  environments without SVG icon support.

## 1.1.0 - 2026-09-10

- Add VM8 Studio for Windows x64 and Linux x86-64: an Assembly editor with syntax
  colors, line numbers, examples, file open/save, and raw-byte export.
- Integrate the C assembler and CPU with live registers, memory and bytecode
  views, input/output ports, breakpoints, instruction highlighting, step,
  run/pause/reset, bounded tracing, and an instruction safety limit.
- Embed searchable offline help, the instruction reference, system guide,
  project license, and third-party notices.
- Show configurable virtual-clock time and active real elapsed time separately.
- Provide a Debian 12-based AppImage and an Ubuntu/Debian installer with an
  application-menu entry, plus optional per-user Linux desktop installation.
- Remove empty trailing lines that produced unnecessary scrollbars in the
  register and timing displays.
- Add in-memory assembly diagnostics and source mappings, Windows cross-builds,
  GUI/timing/installation verification, and updated desktop documentation.
- Keep the existing CPU instruction set, CLI workflows, and VM8 bytecode format.

## 1.0.0 - 2026-09-08

- Release the C17 virtual 8-bit CPU, bounded stack and memory-mapped I/O,
  command-line simulator, interactive monitor, and two-pass assembler.
- Include introductory and Popcount firmware examples, automated C/Bash tests,
  bilingual system guides, and the MIT License.
