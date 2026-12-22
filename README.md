<div align="center">

<br>
<img src="assets/banner.svg" alt="Quern" width="340">
<br><br>

<h3>Bare-metal AI on a custom matrix accelerator</h3>

<p>Compiler and bare-metal RISC-V runtime for running int8 neural networks on a custom matrix accelerator.</p>

<p>
  <img src="https://img.shields.io/badge/compiler-C%2B%2B20-0c8f84?style=flat-square&labelColor=2b2f36" alt="Compiler: C++20">
  <img src="https://img.shields.io/badge/firmware-C-0c8f84?style=flat-square&labelColor=2b2f36" alt="Firmware: C">
  <img src="https://img.shields.io/badge/RISC--V-RV32IM-0c8f84?style=flat-square&labelColor=2b2f36" alt="RISC-V: RV32IM">
  <img src="https://img.shields.io/badge/status-early-e0852b?style=flat-square&labelColor=2b2f36" alt="Status: early">
</p>

</div>

---

A quern is a hand mill: grain goes in, flour comes out. This one grinds numbers.

Neural networks spend most of their time multiplying matrices. Quern is the software side of a small circuit that does only that, 8 × 8 values at a time:

- **The compiler** runs on a computer. It cuts a network into 8 × 8 tiles and lists the commands to send to the circuit.
- **The firmware** runs on a bare RISC-V processor, next to the circuit, with no operating system.

The two halves work on their own today. The compiler is tested on a model of the accelerator written in C++, and the firmware still does its multiplications in software.

## Compiler

```sh
cd compiler
g++ -std=c++20 -O2 compiler.cpp -o compiler
./compiler
```

It compiles a small network that reads handwritten digits, runs the commands, and compares every score with a direct computation:

```text
batch 1: 526 / 540 correct, 144 commands per image, exact
batch 8: 526 / 540 correct, 32 commands per image, exact
batch 64: 526 / 540 correct, 18 commands per image, exact
```

Loading weights is the expensive part. Sharing them between 64 images takes 8 times fewer commands, for the same answers.

## Firmware

On Ubuntu or WSL:

```sh
sudo apt install gcc-riscv64-unknown-elf qemu-system-misc
```

Build and run in an emulated RISC-V board:

```sh
cd firmware
riscv64-unknown-elf-gcc -march=rv32im -mabi=ilp32 -O1 -ffreestanding -nostdlib \
  -Wl,-Ttext=0x80000000 start.S main.c -o quern.elf

qemu-system-riscv32 -M virt -bios none -nographic -kernel quern.elf
```

```text
quern: 2 4 6 8 10 12 14 16
```

Press `Ctrl+A`, then `X` to leave the emulator.

## What is inside

| File | Role |
|---|---|
| [`compiler/compiler.cpp`](compiler/compiler.cpp) | the compiler, and a model of the accelerator to test it |
| [`compiler/export.py`](compiler/export.py) | trains the network and writes `network.txt` and `digits.txt` |
| [`firmware/start.S`](firmware/start.S) | the first code to run: sets up the stack, clears memory, calls `main` |
| [`firmware/main.c`](firmware/main.c) | serial output, and an 8 × 8 matrix multiplication |

## Roadmap

- [x] Boot without an operating system
- [x] Compile one layer, and check it against a direct computation
- [ ] Compile networks with several layers
- [ ] Run compiled commands on the firmware
- [ ] Drive the real accelerator
- [ ] Run on an FPGA board, and measure the speedup

The accelerator will be designed with [Heddle](https://github.com/TwiDev/heddle), a verified FPGA toolchain in Scala.
