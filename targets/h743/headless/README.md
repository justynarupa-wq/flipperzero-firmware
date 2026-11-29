# Headless GUI backend
Compile u8g2_headless.c instead of lib/u8g2/u8g2_glue.c when integrating H743 FBT. It preserves the original Canvas setup and callback ABI, with 128x64 vertical-LSB framebuffer; no physical LCD or SPI access. Existing canvas_commit() already calls registered callbacks after SendBuffer; existing rpc_gui.c streams those callbacks and injects input events. No changes to protobuf or upstream Canvas are necessary at this stage. This backend is not yet linked or tested. Validate framebuffer size 1024, orientation and callback lifetime; then run qFlipper screen-stream/input tests. Input service and RPC session lifecycle remain to be integrated. Do not expose unrestricted remote RPC before authenticated BLE and board-specific update/power/GPIO handlers are implemented.

## Standalone probe
Enable H743_HEADLESS=ON in bringup CMake. Original U8g2 sources (excluding physical glue) are linked; two corner pixels test vertical-LSB layout. Debugger h743_gui_result=0x4755494F indicates the test completed; h743_gui_frame holds 1024 bytes. This does not yet link Canvas or RPC. Build and hardware verification pending.

## Offline framebuffer inspection

Export exactly 1024 bytes of `h743_gui_frame` or `h743_canvas_frame` from a local debugger to a binary file. Convert the dump to a PBM image using only Python's standard library:

```sh
python targets/h743/headless/framebuffer_preview.py frame.bin frame.pbm
python -m unittest discover -s targets/h743/headless -p 'test_*.py'
```

The converter rejects incorrect dump sizes and does not overwrite existing images. Host tests cover the corners, page boundaries, and all-black/all-white buffers. This validates the offline converter, not the firmware or physical board.

For terminal-only inspection, use `python targets/h743/headless/framebuffer_preview.py frame.bin --text`. The output contains 64 rows of 256 characters (two per pixel); use a wide terminal. Additional host tests check terminal orientation and CLI refusal to overwrite an existing output file.
