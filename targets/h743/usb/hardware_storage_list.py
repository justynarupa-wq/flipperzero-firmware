"""Verify root and card directory listing without printing other file names."""
import argparse
import sys
import time
from pathlib import Path
import serial

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("port")
parser.add_argument("bindings",type=Path)
args=parser.parse_args()
sys.path.insert(0,str(args.bindings))
import flipper_pb2
from google.protobuf.internal.encoder import _VarintBytes
from google.protobuf.internal.decoder import _DecodeVarint32

with serial.Serial(port=None,baudrate=115200,timeout=20,write_timeout=3) as port:
    port.dtr=False;port.port=args.port;port.open();time.sleep(0.1);port.dtr=True
    prompt=b"\r\n\r\n>: "
    if port.read(len(prompt))!=prompt: raise SystemExit("CLI prompt missing")
    command=b"start_rpc_session\r";port.write(command)
    if port.read(len(command)+1)!=command+b"\n": raise SystemExit("RPC handshake failed")
    for ident,path,expected,with_md5 in ((40,"/","ext",False),(41,"/ext","H743TEST.BIN",False),
                                          (42,"/ext","H743TEST.BIN",True)):
        request=flipper_pb2.Main(command_id=ident);request.storage_list_request.path=path
        request.storage_list_request.include_md5=with_md5
        data=request.SerializeToString();port.write(_VarintBytes(len(data))+data)
        found=False;count=0
        while True:
            prefix=bytearray()
            while len(prefix)<5:
                byte=port.read(1)
                if not byte: raise SystemExit(f"Timeout listing {path}")
                prefix.extend(byte)
                if not byte[0]&0x80: break
            size,_=_DecodeVarint32(prefix,0)
            if size>512: raise SystemExit("Oversized response")
            data=port.read(size)
            if len(data)!=size: raise SystemExit("Truncated response")
            response=flipper_pb2.Main.FromString(data)
            if response.command_id!=ident or response.WhichOneof("content")!="storage_list_response":
                raise SystemExit(f"List failed: {response}")
            for entry in response.storage_list_response.file:
                count+=1
                if entry.name.upper()==expected.upper():
                    found=True
                    if with_md5 and entry.md5sum!="cd78cc56979a5e3cce5c1b6e3ec4203d":
                        raise SystemExit("Unexpected MD5 for the test file")
            if count>10000: raise SystemExit("Unexpectedly large listing")
            if not response.has_next: break
        if not found: raise SystemExit(f"Expected entry absent in {path}")
        print(f"Listing {path}: {count} entries; expected entry found" + (" with matching MD5" if with_md5 else ""))
