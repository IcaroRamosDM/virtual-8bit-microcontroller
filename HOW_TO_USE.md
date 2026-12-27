# VM8 Studio · First run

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
loads the current input and starts the assembled program from the beginning.

## Explore and troubleshoot

- Use **Reset**, then **Step** (F10) to watch one instruction at a time.
- At 1 MHz the first run takes 126 microseconds of simulated time. **Speed**
  changes how quickly you see the steps. It leaves the cycle count unchanged.
- If assembly fails, read the error in the log, correct the highlighted
  instruction and assemble again. Reload the example to start over.
- Press **F1** to search the instruction reference or open the system guide
  in English or Brazilian Portuguese.

For more examples, see the [desktop manual](https://github.com/IcaroRamosDM/virtual-8bit-microcontroller/blob/main/docs/STUDIO.md).
