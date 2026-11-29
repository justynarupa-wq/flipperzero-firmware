# H743 local bring-up validation plan

Keep each gate independently reproducible. A source file or CMake option does not constitute a passing test.

| Gate | Acceptance evidence | Status |
| --- | --- | --- |
| Host framebuffer diagnostics | Python tests pass; known pixel positions render correctly | Implemented, host tests available |
| Baseline build | Pinned dependencies, ARM toolchain version, ELF and linker map | Pending |
| Clock and memory | Board revision confirmed; measured tick and stable local task execution | Pending |
| Local GUI | 1024-byte debugger dump, correct orientation, benign local drawing | Pending |
| Read-only storage | Known test file read; missing card handled without crash | Pending |
| USB diagnostics | Authorized USB identifiers; local echo and disconnect/reconnect tests | Pending |
| Reliability | Repeated local boot, heap and stack observations, documented failure results | Pending |

Record exact commit, build options, toolchain version and board revision for every hardware test. Keep unverified features marked pending. Do not enable remote command execution, RF operations or device update paths as part of these validation gates.
