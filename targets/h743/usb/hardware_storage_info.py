"""Request /ext capacity via RPC; requires generated protobuf Python bindings."""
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
    if port.read(len(b"\r\n\r\n>: ")) != b"\r\n\r\n>: ":
        raise SystemExit("CLI prompt missing")
    port.write(b"start_rpc_session\r")
    if port.read(len(b"start_rpc_session\r\n")) != b"start_rpc_session\r\n":
        raise SystemExit("RPC handshake failed")
    request = flipper_pb2.Main(command_id=7)
    request.storage_info_request.path = "/ext"
    data = request.SerializeToString()
    port.write(_VarintBytes(len(data)) + data)
    prefix = bytearray()
    while len(prefix) < 5:
        byte = port.read(1)
        if not byte:
            raise SystemExit("Timed out waiting for storage response")
        prefix.extend(byte)
        if not byte[0] & 0x80:
            break
    size, _ = _DecodeVarint32(prefix, 0)
    if size > 512:
        raise SystemExit("Oversized response")
    data = port.read(size)
    if len(data) != size:
        raise SystemExit("Truncated response")
    response = flipper_pb2.Main.FromString(data)
    if response.command_id != 7 or response.WhichOneof("content") != "storage_info_response":
        request = flipper_pb2.Main(command_id=8)
        request.property_get_request.key = "h743.storage.status"
        data = request.SerializeToString()
        port.write(_VarintBytes(len(data)) + data)
        prefix = bytearray()
        while len(prefix) < 5:
            byte = port.read(1)
            if not byte:
                raise SystemExit(f"Storage unavailable: {response}; diagnostic timeout")
            prefix.extend(byte)
            if not byte[0] & 0x80:
                break
        size, _ = _DecodeVarint32(prefix, 0)
        diagnostic = flipper_pb2.Main.FromString(port.read(size))
        raise SystemExit(f"Storage unavailable: {response}; diagnostic: {diagnostic}")
    print(f"Total: {response.storage_info_response.total_space} bytes; free: {response.storage_info_response.free_space} bytes")
    for ident, path in ((9, "/ext"), (10, "/ext/__h743_codex_missing_6c913d40__"),
                        (11, "/ext/../outside")):
        request = flipper_pb2.Main(command_id=ident)
        request.storage_stat_request.path = path
        data = request.SerializeToString()
        port.write(_VarintBytes(len(data)) + data)
        prefix = bytearray()
        while len(prefix) < 5:
            byte = port.read(1)
            if not byte:
                raise SystemExit(f"Stat timeout: {path}")
            prefix.extend(byte)
            if not byte[0] & 0x80:
                break
        size, _ = _DecodeVarint32(prefix, 0)
        if size > 512:
            raise SystemExit("Oversized stat response")
        data = port.read(size)
        if len(data) != size:
            raise SystemExit("Truncated stat response")
        response = flipper_pb2.Main.FromString(data)
        if response.command_id != ident:
            raise SystemExit("Unexpected response id")
        if ident == 9 and (response.WhichOneof("content") != "storage_stat_response" or
                           response.storage_stat_response.file.type != 1):
            raise SystemExit(f"Invalid root directory response: {response}")
        if ident == 10 and response.command_status != flipper_pb2.ERROR_STORAGE_NOT_EXIST:
            raise SystemExit(f"Unexpected missing-file response: {response}")
        if ident == 11 and response.command_status != flipper_pb2.ERROR_STORAGE_INVALID_PARAMETER:
            raise SystemExit(f"Traversal was not rejected: {response}")
        print(f"Stat {path}: passed")
