"""Read-only USB RPC smoke test; requires pyserial and an explicit port."""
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
    port.write(b"start_rpc_session\r")
    reply = port.read(len(b"start_rpc_session\r\n"))
    if reply != b"start_rpc_session\r\n":
        raise SystemExit(f"Session handshake failed: {reply!r}")
    port.write(bytes.fromhex("05 08 01 ba 02 00"))
    version = port.read(8)
    if version != bytes.fromhex("07 08 01 c2 02 02 10 19"):
        raise SystemExit(f"Unexpected version response: {version.hex()}")
    port.write(bytes.fromhex("04 08 02 2a 00"))
    ping = port.read(5)
    if ping != bytes.fromhex("04 08 02 32 00"):
        raise SystemExit(f"Unexpected ping response: {ping.hex()}")
    print("RPC handshake, protobuf version 0.25 and empty ping passed")
