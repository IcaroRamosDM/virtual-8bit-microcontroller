"""Drive the focused FLTK editor through X11 on a private Xvfb display."""

import ctypes as c
import re
import subprocess
import sys
import time


def wait_for_window(process):
    deadline = time.monotonic() + 6
    while process.poll() is None and time.monotonic() < deadline:
        tree = subprocess.check_output(["xwininfo", "-root", "-tree"], text=True)
        match = re.search(r'(0x[0-9a-f]+) "VM8 Studio / Untitled.asm"', tree)
        if match:
            return int(match[1], 16)
        time.sleep(0.05)
    raise RuntimeError("The Studio editor did not appear")


def send_shortcut(window, enter):
    x = c.CDLL("libX11.so.6")
    xtest = c.CDLL("libXtst.so.6")
    x.XOpenDisplay.restype = c.c_void_p
    display = c.c_void_p(x.XOpenDisplay(None))
    if not display:
        raise RuntimeError("A private Xvfb display is required")
    try:
        x.XSetInputFocus(display, c.c_ulong(window), 2, 0)
        control = 0xFFE3
        for symbol, down in [(control, True), (enter, True), (enter, False), (control, False)]:
            code = x.XKeysymToKeycode(display, symbol)
            if not code or not xtest.XTestFakeKeyEvent(display, code, int(down), 0):
                raise RuntimeError("Could not send shortcut")
        x.XSync(display, False)
    finally:
        x.XCloseDisplay(display)


def check(executable):
    for key in (0xFF0D, 0xFF8D):  # Return and keypad Enter
        with subprocess.Popen([executable, "--ui-shortcut-test"]) as process:
            try:
                send_shortcut(wait_for_window(process), key)
                if process.wait(timeout=10):
                    raise AssertionError("Ctrl+Enter must assemble without editing the source")
            finally:
                if process.poll() is None:
                    process.terminate()
    print("Focused editor: Ctrl+Enter and Ctrl+keypad Enter passed.")


if __name__ == "__main__":
    check(sys.argv[1])
