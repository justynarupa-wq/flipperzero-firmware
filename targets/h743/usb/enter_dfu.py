"""Request a reboot into the H743 ROM DFU bootloader over the USB CLI."""
import argparse
import serial
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("port")
args = parser.parse_args()
with serial.Serial(port=None, baudrate=115200, timeout=3, write_timeout=3) as port:
    port.dtr = False
    port.port = args.port
    port.open()
    time.sleep(0.1)
    port.dtr = True
    prompt = port.read(len(b"\r\n\r\n>: "))
    if prompt != b"\r\n\r\n>: ":
        raise SystemExit(f"CLI prompt missing: {prompt!r}")
    port.write(b"h743_enter_dfu\r")
    reply = port.read(len(b"Entering DFU\r\n"))
    if reply != b"Entering DFU\r\n":
        raise SystemExit(f"DFU request was not acknowledged: {reply!r}")
    print("DFU request acknowledged; waiting for USB re-enumeration")
    time.sleep(2)
    try:
        port.in_waiting
    except serial.SerialException:
        print("Serial connection closed; verify the DFU device with dfu-util -l")
    else:
        raise SystemExit("Serial port remains available; DFU transition was not observed")
