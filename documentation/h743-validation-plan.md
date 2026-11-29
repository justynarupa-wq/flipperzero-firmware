# H743 local bring-up validation plan

Keep each gate independently reproducible. A source file or CMake option does not constitute a passing test.

| Gate | Acceptance evidence | Status |
| --- | --- | --- |
| Host framebuffer diagnostics | Python tests pass; known pixel positions render correctly | Implemented, host tests available |
| Baseline build | Pinned dependencies, ARM toolchain version, ELF and linker map | Built locally with CubeH7 v1.11.2 and ARM GNU 12.2.1; CI validation pending |
| Clock and memory | Board revision confirmed; measured tick and stable local task execution | Pending |
| Local GUI | 1024-byte debugger dump, correct orientation, benign local drawing | Pending |
| Read-only storage | Known test file read; missing card handled without crash | Pending |
| USB diagnostics | Authorized USB identifiers; local echo and disconnect/reconnect tests | Pending |
| Reliability | Repeated local boot, heap and stack observations, documented failure results | Pending |

Record exact commit, build options, toolchain version and board revision for every hardware test. Keep unverified features marked pending. Do not enable remote command execution, RF operations or device update paths as part of these validation gates.

The standalone runtime, runtime plus USB probe, and runtime plus headless canvas configurations also compiled locally with these dependencies. The USB build used 0x0000 dummy identifiers for compilation only and must not be flashed. Compilation is not evidence of USB enumeration, RPC, or a complete FBT target.
