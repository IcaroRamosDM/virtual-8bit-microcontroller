# VM8 Studio · First run

English · [Português brasileiro](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/HOW_TO_USE.pt-BR.md) · [Español](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/HOW_TO_USE.es.md)

Open **VM8 Studio** from the application menu after installing the Debian
package. For a portable copy, open the AppImage on Linux or `vm8-studio.exe`
on Windows. The examples and help work offline.

## Count the ones in a byte

1. Choose **Examples > Popcount**. Save your own work before switching examples.
2. Set **Input (0xEE)** to `0xA5` and click **Apply**.
3. Click **Assemble** (Ctrl+Enter), then **Run** (F5).
4. In the CPU panel, look for **HALTED**, `OUT = 0x04` and **126 cycles**.
   The byte `0xA5` is `10100101` in binary. Four of its bits are set.

Change the input to `0xFF`, click **Reset**, then **Run**. All eight bits
are set, so the output should now be `0x08` after 138 cycles. **Reset**
loads the current input and leaves the CPU ready at the first instruction.

## Follow the program on desktop 1.2.0

Set **Input** to `0xA5` and click **Apply**. Choose **Flowchart** (F7).
Follow **Next**, **Call**, **Yes** and **Return** to reach the loop.
The `JNZ` box reports seven jumps back and one exit. Click **Go to source**
to locate the block in the editor. Press **F2** for a diagram of the CPU.
Press **Esc** to close the diagram.

Studio opens with **View > Identity colors** checked. Clear it to use the
classic palette for this session. Check it again to restore the default.

## Follow the program on Android

In VM8 Studio for Android 1.1.0 or later, choose **Files > Popcount example**. On **CPU**, apply
`0xA5` using **Apply input and clock**. Tap **Assemble** and **Run**.
Once you see `OUT 0x04`, tap **Flowchart**. Follow **Next → 0x0E** and
**Call → 0x1C**. Compare the **Yes** and **No** paths. The first visit
shows the registers and flags before and after that block. **Back**
retraces your choices. **Go to source** moves the cursor to its first line.

**Flowchart** pauses execution. It assembles edited text first, so a new
build resets the CPU. An existing build retains its registers, trace and
breakpoints. A separate preview runs with the applied input for at most
10,000 instructions. A zero visit count means this input took a different
path. RET only shows destinations observed in the preview.

For the eight stages of an instruction, open **Help > Processor**.
**Help > Use classic colors** changes the colors until you switch back
or start a new session. Save your source with **Files > Save source…**
before replacing a draft.

## Explore and troubleshoot on desktop

- Use **Reset**, then **Step** (F10) to watch one instruction at a time.
- At 1 MHz the first run takes 126 microseconds of simulated time. **Speed**
  changes how quickly you see the steps. It leaves the cycle count unchanged.
- If assembly fails, the CPU heading identifies the previous output and
  the input read by Popcount. Applying a new input leaves that result intact.
  Read the error in the log. Press **F4** to return to the highlighted line,
  correct it and press **Ctrl+Enter**. Check for zero cycles before **Run**.
- Press **F1** to search the instruction reference or open the system guide
  in English or Brazilian Portuguese.

For more examples, see the [desktop manual](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/docs/STUDIO.md).
