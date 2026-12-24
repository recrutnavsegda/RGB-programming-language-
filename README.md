# RGB-Stack: Steganographic Payload Execution & AOT Transpiler

**RGB-Stack** is a Turing-complete, 2D stack-based virtual machine and Ahead-of-Time (AOT) transpiler designed to explore **media-based steganography**, **code obfuscation**, and **covert payload execution** within uncompressed ASCII `PPM` (`P3`) images.

Instead of storing executable bytecode in traditional binary sections, RGB-Stack encodes instructions directly into the Red (`R`), Green (`G`), and Blue (`B`) color channels of an image while preserving visual carrier integrity across unused channels.

---

## Security & Architectural Concepts

- **Covert Channel & Steganographic Embedding:** `show/convert.py` injects instruction pixels into a host image (`bg.ppm`). For opcodes that do not consume `arg1` (`G`) or `arg2` (`B`), the transpiler ignores those channels, allowing original carrier color values to remain intact and reducing visual artifacts.
- **2D Spatial Control-Flow Obfuscation:** Instructions are fetched in row-major order ($x \in [0, w - 1]$, $y \in [0, h - 1]$), while unconditional (`JMP`) and conditional (`JZ`) branches jump across arbitrary 2D pixel coordinates (`L_y_x`). This breaks linear disassembly patterns and obscures execution flow inside image geometry.
- **Static AOT Compilation Pipeline:** Rather than shipping a detectable runtime interpreter, `translator.cpp` compiles the image payload directly into standalone native C++ (`out.cpp`), eliminating runtime VM signatures.
- **Memory Safety & Hardened Parsing:**
  - Operates on an isolated, unbounded stack over $\mathbb{Z}_{256}$ (modulo-256 arithmetic) with safe underflow-to-zero semantics.
  - Features a strict, bounds-checked `PPM P3` lexer (`translator.cpp`) resilient against malformed headers, inline `#` comments, integer overflow (`w * h`), and out-of-bounds jump targets (which trigger clean termination).

---

## Instruction Set Architecture (ISA)

Each pixel represents a 3-channel instruction word (`R` = Opcode, `G` = `arg1`, `B` = `arg2`). Unrecognized `R` values act as `NOP` sleds while preserving spatial coordinate alignment.

| Opcode (`R`) | Mnemonic | Operand 1 (`G`) | Operand 2 (`B`) | Security / Execution Semantics |
| :---: | :--- | :--- | :--- | :--- |
| `0` | `COMMENT` | *Carrier data* | *Carrier data* | `NOP` sled; preserves full RGB carrier pixel values. |
| `1` | `IN` | *Carrier data* | *Carrier data* | Reads 1 byte from `stdin` onto the stack (`0` on `EOF`). |
| `2` | `OUT` | *Carrier data* | *Carrier data* | Pops `top` and writes it to `stdout` as an ASCII character. |
| `3` | `ADD` | `imm8` (`0..255`) | *Carrier data* | `top = (top + G) mod 256` (pushes `G` if stack is empty). |
| `4` | `SUB` | `imm8` (`0..255`) | *Carrier data* | `top = (top - G) mod 256` (pushes `(256 - G) mod 256` if empty). |
| `5` | `JMP` | `target_x` | `target_y` | Unconditional spatial jump to `(x, y)` (`L_y_x`); out-of-bounds halts safely. |
| `6` | `PICK` | `depth` ($n$) | *Carrier data* | Copies the $n$-th stack item from top (`0` = `DUP`; `0` on underflow). |
| `7` | `PUSH` | `imm8` (`0..255`) | *Carrier data* | Pushes `G mod 256` onto the stack. |
| `8` | `POP` | *Carrier data* | *Carrier data* | Discards `top` (safe no-op on empty stack). |
| `9` | `JZ` | `target_x` | `target_y` | Pops `top` (`0` if empty); jumps to `(x, y)` if `0` (halts if out-of-bounds). |

---

## Repository Structure

```text
├── show/
│   ├── bg.ppm           # Clean carrier background image
│   ├── code.ppm         # Encoded instruction payload
│   └── convert.py       # Steganographic injector (embeds code.ppm into bg.ppm)
├── translator.cpp       # Hardened AOT transpiler (PPM P3 -> C++)
├── program.ppm          # Composite stego-image ready for compilation
└── out.cpp              # Generated native C++ payload source
```

---

## Build & Reproduction

### Prerequisites
- C++17 compiler (`g++` / `clang++`)
- Python 3 with `Pillow` (`pip install pillow`)

### Execution Workflow

1. **Inject instruction payload into the carrier image:**
   ```bash
   python show/convert.py
   ```
   *Outputs composite stego-image `program.ppm` in the repository root.*

2. **Build and run the AOT transpiler:**
   ```bash
   g++ -O2 -Wall -Wextra translator.cpp -o translator
   ./translator
   ```
   *Parses `program.ppm` and emits `out.cpp` (custom paths supported via `./translator <input.ppm> <output.cpp>`).*

3. **Compile and execute the extracted payload:**
   ```bash
   g++ -O2 -Wall -Wextra out.cpp -o out
   ./out
   ```

---

## Disclaimer

This project was developed strictly for **educational purposes and security research** (exploring data encoding, static transpilation, and steganographic principles).
