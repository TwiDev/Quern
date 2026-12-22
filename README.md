<div align="center">

<br>
<img src="assets/banner.svg" alt="Quern" width="340">
<br><br>

<h3>Bare-metal AI firmware for a custom matrix accelerator</h3>

<p>From the first instruction after reset to a running neural network, with no operating system.</p>

<p>
  <img src="https://img.shields.io/badge/C-bare_metal-0c8f84?style=flat-square&labelColor=2b2f36" alt="C: bare metal">
  <img src="https://img.shields.io/badge/RISC--V-RV32IM-0c8f84?style=flat-square&labelColor=2b2f36" alt="RISC-V: RV32IM">
  <img src="https://img.shields.io/badge/status-early-e0852b?style=flat-square&labelColor=2b2f36" alt="Status: early">
</p>

</div>

---

A quern is a hand mill: grain goes in, flour comes out. This one grinds numbers.

Quern boots on a bare RISC-V processor and multiplies matrices, the operation that neural networks spend most of their time on. Today the processor does the work itself. The goal is to hand it over to a dedicated circuit.

## Quick start

On Ubuntu or WSL:

```sh
sudo apt install gcc-riscv64-unknown-elf qemu-system-misc
```

Build and run in an emulated RISC-V board:

```sh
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
| [`start.S`](start.S) | the first code to run: sets up the stack, clears memory, calls `main` |
| [`main.c`](main.c) | serial output, and an 8 × 8 matrix multiplication |

## Roadmap

- [x] Boot without an operating system
- [x] Print over the serial port
- [x] Multiply matrices in software
- [ ] Receive data from a computer
- [ ] Drive the matrix accelerator
- [ ] Recognise handwritten digits
- [ ] Run on a real FPGA board, and measure the speedup

The accelerator will be designed with [Heddle](https://github.com/TwiDev/heddle), a verified FPGA toolchain in Scala.
