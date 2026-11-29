"""Request a reboot into the H743 ROM DFU bootloader over the USB CLI."""
import argparse
import serial

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("port")
args = parser.parse_args()
with serial.Serial(args.port, 115200, timeout=3, write_timeout=3) as port:
    prompt = port.read(len(b"\r\n\r\n>: "))
    if prompt != b"\r\n\r\n>: ":
        raise SystemExit(f"CLI prompt missing: {prompt!r}")
    port.write(b"h743_enter_dfu\r")
    reply = port.read(len(b"Entering DFU\r\n"))
    if reply != b"Entering DFU\r\n":
        raise SystemExit(f"DFU request was not acknowledged: {reply!r}")
    print("DFU request acknowledged; waiting for USB re-enumeration")
