"""Read an explicitly named file via RPC and report length and SHA-256."""
import argparse
import hashlib
import sys
import time
from pathlib import Path
import serial

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("port")
parser.add_argument("bindings", type=Path)
parser.add_argument("path")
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
    request = flipper_pb2.Main(command_id=27)
    request.storage_read_request.path = args.path
    encoded = request.SerializeToString()
    port.write(_VarintBytes(len(encoded)) + encoded)
    digest = hashlib.sha256()
    total = 0
    while True:
        prefix = bytearray()
        while len(prefix) < 5:
            byte = port.read(1)
            if not byte:
                raise SystemExit("Timed out reading RPC frame")
            prefix.extend(byte)
            if not byte[0] & 0x80:
                break
        size, _ = _DecodeVarint32(prefix, 0)
        if size > 512:
            raise SystemExit("Oversized RPC frame")
        data = port.read(size)
        if len(data) != size:
            raise SystemExit("Truncated RPC frame")
        response = flipper_pb2.Main.FromString(data)
        if response.command_id != 27 or response.WhichOneof("content") != "storage_read_response":
            raise SystemExit(f"Read failed: {response}")
        chunk = response.storage_read_response.file.data
        digest.update(chunk)
        total += len(chunk)
        if not response.has_next:
            break
    print(f"Read {total} bytes; SHA-256 {digest.hexdigest()}")
