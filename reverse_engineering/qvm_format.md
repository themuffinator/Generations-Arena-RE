# QVM Format (Quake III Arena)

Reference specification of the Quake III Arena QVM v1 binary format observed across `ref/QVM/Generations_099f/`, `ref/QVM/Generations_099e/`, `ref/QVM/Quake3Arena_132b/`, and `ref/QVM/Missionpack_132b/`.

## Header (v1)
Little-endian 32-bit unsigned integers, 8 fields total (32 bytes):
1. `vmMagic` = `0x12721444` (`VM_MAGIC`)
2. `instructionCount` — total number of VM instructions (opcodes, not bytes)
3. `codeOffset` — byte offset to code section (always `32` for v1)
4. `codeLength` — byte length of code section
5. `dataOffset` — byte offset to initialized data section (`codeOffset + codeLength`)
6. `dataLength` — byte length of initialized 32-bit `.data` segment
7. `litLength` — byte length of byte-addressed `.lit` (string/constant literal) segment
8. `bssLength` — byte length of zero-initialized `.bss` segment (not stored on disk)

File length on disk equals `dataOffset + dataLength + litLength`.

## Address Spaces
Q3VM uses a **Harvard architecture** with two distinct address spaces:
- **Code space**: indexed by **instruction index** (`0 .. instructionCount - 1`). Branches (`OP_JUMP`, `OP_EQ`..`OP_GEF`) and direct function calls (`OP_CONST <target>; OP_CALL`) use instruction indices, not byte offsets. Negative call targets (`-1`, `-2`, ...) invoke engine syscalls (`trap_*` in `*_syscalls.asm`, where `equ trap_Foo -N` maps to `syscallNum = -(target + 1)`).
- **Data space**: linear byte addresses starting at `0`:
  - `[0, dataLength)`: initialized `.data` (4-byte little-endian words)
  - `[dataLength, dataLength + litLength)`: `.lit` (NUL-terminated ASCII strings & byte literals)
  - `[dataLength + litLength, dataLength + litLength + bssLength)`: zero-initialized `.bss`
  - Stack frames grow downward from the top of the VM data hunk; `OP_LOCAL <offset>` computes `programStack + offset`. Parameters to the current function live at `OP_LOCAL (frameSize + 8 + 4*argIndex)`; outgoing call arguments are stored via `OP_ARG (8 + 4*argIndex)`.

## Instruction Encoding
Variable-length bytecode stream starting at `codeOffset`:
- **4-byte little-endian signed immediate** (5 bytes total):
  `OP_ENTER` (3), `OP_LEAVE` (4), `OP_CONST` (8), `OP_LOCAL` (9),
  `OP_EQ` (11), `OP_NE` (12), `OP_LTI` (13), `OP_LEI` (14), `OP_GTI` (15), `OP_GEI` (16),
  `OP_LTU` (17), `OP_LEU` (18), `OP_GTU` (19), `OP_GEU` (20),
  `OP_EQF` (21), `OP_NEF` (22), `OP_LTF` (23), `OP_LEF` (24), `OP_GTF` (25), `OP_GEF` (26),
  `OP_BLOCK_COPY` (34)
- **1-byte unsigned immediate** (2 bytes total):
  `OP_ARG` (33)
- **No immediate** (1 byte total):
  all remaining opcodes (`OP_CALL`, `OP_PUSH`, `OP_POP`, `OP_JUMP`, `OP_LOAD1/2/4`, `OP_STORE1/2/4`, `OP_SEX8/16`, integer/float ALU ops `OP_NEGI`..`OP_CVFI`).

## Function Layout
Every compiled C function begins with `OP_ENTER <frameSize>` and ends with `OP_LEAVE <frameSize>`.
- Function `#0` is always `vmMain(int command, int arg0, ...)` at instruction index `0`.
- Syscall stubs in `*_syscalls.asm` do not emit `OP_ENTER`; they are resolved directly by `q3asm` into `OP_CONST <-N>` constants.
