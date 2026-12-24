# RGB-Stack

**RGB-Stack** is a Turing-complete, 2D esoteric stack-based programming language and Ahead-of-Time (AOT) transpiler where executable instructions are encoded directly into the RGB color channels of an ASCII `PPM` (`P3`) image.

Beyond functioning as a visual programming medium, the architecture supports basic steganographic embedding: unused color channels preserve the original pixel values of a carrier image without altering program semantics.

---

## Architecture & Execution Model

- **Instruction Fetch:** The transpiler parses the image in row-major order, top-to-bottom and left-to-right ($x \in [0, w - 1]$, $y \in [0, h - 1]$).
- **Memory Model:** Execution operates on a single unbounded stack of 8-bit unsigned integers ($\mathbb{Z}_{256}$, arithmetic modulo $256$). Popping or reading from an empty stack safely underflows to `0`.
- **Pixel Encoding:** Each pixel acts as a 3-channel instruction word:
  - **`R` (Red):** Opcode (`0–9`). Unrecognized values act as `NOP` labels while preserving coordinate alignment.
  - **`G` (Green):** Primary operand (`arg1`).
  - **`B` (Blue):** Secondary operand (`arg2`).
- **Channel Preservation:** For instructions that do not require `arg1` or `arg2`, the corresponding `G` and `B` channels are ignored by the compiler, allowing arbitrary background imagery to remain visually intact.
- **Compilation Pipeline:** Rather than interpreting pixels at runtime, `translator.cpp` performs static AOT translation of `program.ppm` into native C++ (`out.cpp`) using labeled control flow (`L_y_x`), enabling full compiler optimizations via `g++`.

---

## Instruction Set Architecture (ISA)

| Opcode (`R`) | Mnemonic | Operand 1 (`G`) | Operand 2 (`B`) | Semantics |
| :---: | :--- | :--- | :--- | :--- |
| `0` | `COMMENT` | — | — | No-operation (`NOP`); ignored during execution. |
| `1` | `IN` | — | — | Reads a single byte from `stdin` and pushes it onto the stack (pushes `0` on `EOF`). |
| `2` | `OUT` | — | — | Pops the top element of the stack and writes it to `stdout` as an ASCII character. |
| `3` | `ADD` | `imm8` (`0..255`) | — | Replaces `top` with `(top + G) mod 256`. If the stack is empty, pushes `G`. |
| `4` | `SUB` | `imm8` (`0..255`) | — | Replaces `top` with `(top - G) mod 256`. If the stack is empty, pushes `(256 - G) mod 256`. |
| `5` | `JMP` | `x` coordinate | `y` coordinate | Unconditional jump to pixel `(x, y)` (label `L_y_x`). Out-of-bounds coordinates halt execution cleanly. |
| `6` | `PICK` | `depth` ($n$) | — | Copies the $n$-th element from the top onto the stack (`0` duplicates `top`; pushes `0` if depth exceeds stack size). |
| `7` | `PUSH` | `imm8` (`0..255`) | — | Pushes `G mod 256` onto the top of the stack. |
| `8` | `POP` | — | — | Discards the top element of the stack (no-op if the stack is empty). |
| `9` | `JZ` | `x` coordinate | `y` coordinate | Pops `top` (or `0` if empty); if equal to `0`, jumps to `(x, y)` (halts if out-of-bounds). |

---

## Repository Structure

```text
├── show/
│   ├── bg.ppm           # Carrier background image
│   ├── code.ppm         # Raw encoded instruction pixels
│   └── convert.py       # Embedding utility (injects code.ppm into bg.ppm via Pillow)
├── translator.cpp       # AOT transpiler (PPM P3 -> C++)
├── program.ppm          # Generated composite image ready for compilation
└── out.cpp              # Transpiled C++ source output
```

---

## Build & Usage

### Prerequisites
- C++ compiler supporting C++17 or later (`g++` / `clang++`)
- Python 3 with `Pillow` (`pip install pillow`) for image embedding

### Step-by-Step Execution

1. **Embed program pixels into the carrier image** (run from project root):
   ```bash
   python show/convert.py
   ```
   *Generates `program.ppm` in the root directory (`base.parent / "program.ppm"`).*

2. **Compile and run the AOT transpiler:**
   ```bash
   g++ -O2 -Wall -Wextra translator.cpp -o translator
   ./translator
   ```
   *Parses `program.ppm` and emits `out.cpp` (custom paths supported via `./translator <input.ppm> <output.cpp>`).*

3. **Compile and execute the generated binary:**
   ```bash
   g++ -O2 -Wall -Wextra out.cpp -o out
   ./out
   ```
