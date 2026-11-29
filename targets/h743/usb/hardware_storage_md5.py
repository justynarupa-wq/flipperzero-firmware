"""Verify the RPC MD5 command against the previously created test file."""
import argparse
import sys
import time
from pathlib import Path
import serial

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("port")
parser.add_argument("bindings", type=Path)
args = parser.parse_args()
sys.path.insert(0, str(args.bindings))
import flipper_pb2
from google.protobuf.internal.encoder import _VarintBytes
from google.protobuf.internal.decoder import _DecodeVarint32

with serial.Serial(port=None, baudrate=115200, timeout=20, write_timeout=3) as port:
    port.dtr = False
    port.port = args.port
    port.open()
    time.sleep(0.1)
    port.dtr = True
    prompt = b"\r\n\r\n>: "
    if port.read(len(prompt)) != prompt:
        raise SystemExit("CLI prompt missing")
    command = b"start_rpc_session\r"
    port.write(command)
    if port.read(len(command) + 1) != command + b"\n":
        raise SystemExit("RPC handshake failed")
    for ident, path, expected in ((50, "/ext/H743TEST.BIN", "cd78cc56979a5e3cce5c1b6e3ec4203d"),
                                   (51, "/ext/H743-MISSING.BIN", None)):
        request = flipper_pb2.Main(command_id=ident)
        request.storage_md5sum_request.path = path
        encoded = request.SerializeToString()
        port.write(_VarintBytes(len(encoded)) + encoded)
        prefix = bytearray()
        while len(prefix) < 5:
            byte = port.read(1)
            if not byte:
                raise SystemExit("Timed out reading RPC response")
            prefix.extend(byte)
            if not byte[0] & 0x80:
                break
        size, _ = _DecodeVarint32(prefix, 0)
        if size > 512:
            raise SystemExit("Oversized RPC response")
        data = port.read(size)
        if len(data) != size:
            raise SystemExit("Truncated RPC response")
        response = flipper_pb2.Main.FromString(data)
        if response.command_id != ident or response.has_next:
            raise SystemExit(f"Unexpected response: {response}")
        if expected is None:
            if response.command_status != flipper_pb2.ERROR_STORAGE_NOT_EXIST:
                raise SystemExit(f"Unexpected missing-file response: {response}")
            print("Missing file returned the expected error")
        else:
            if (response.command_status != flipper_pb2.OK or
                    response.WhichOneof("content") != "storage_md5sum_response" or
                    response.storage_md5sum_response.md5sum != expected):
                raise SystemExit(f"Unexpected MD5 response: {response}")
            print(f"MD5 matches: {expected}")
