# TeiOS – A Minimal x86 Operating System

![TeiOS Mascot](mascot.jpg)

TeiOS is a minimal x86 32-bit Protected Mode operating system developed as part of the IF2130 Operating Systems course at Institut Teknologi Bandung (2025/2026).

| Table of Contents                             |
| --------------------------------------------- |
| [Overview](#overview)                         |
| [System Requirements](#system-requirements)   |
| [How to Run](#how-to-run)                     |
| [Project Structure](#project-structure) |
| [Implemented Features](#implemented-features) |
| [Contributors](#contributors)                 |

## Overview

TeiOS is built from scratch using assembly and C with full control over memory, interrupts, hardware drivers, and system-level abstractions. The goal is to provide a hands-on understanding of protected-mode x86 OS development.


## System Requirements

To build and run TeiOS, the following tools are required:

* **Assembler:** NASM (Netwide Assembler)
* **C Compiler:** GCC with i386 target support
* **Linker:** GNU ld
* **Emulator:** QEMU (qemu-system-i386)
* **Build Tools:** GNU Make
* **ISO Generator:** genisoimage
* **Debugger (Optional):** GDB
* **Host OS:** Linux, WSL, or macOS

### Installing Dependencies (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install gcc nasm ld-dev qemu-system-x86 make genisoimage
```

## How to Run

### Build and Execute

1. **Clone the repository:**

   ```bash
   git clone https://github.com/labsister23/tugas-besar-os-teios.git
   cd tugas-besar-os-teios
   ```

2. **Create disk and insert shell program:**

   ```bash
   make disk insert-shell
   ```

3. **Build the operating system:**

   ```bash
   make build
   ```

4. **Run on QEMU:**

   ```bash
   make run
   ```

### Makefile Commands

* **Storage preparation:**

  * `make disk`: Creates `storage.bin` (4 MiB capacity)
  * `make insert-shell`: Inserts the main shell program into the storage

* **Build and execution:**

  * `make build`: Compiles the kernel and generates the bootable ISO
  * `make run`: Builds and runs the OS on QEMU

* **Utility:**

  * `make clean`: Removes build outputs and temporary files


### Using VS Code

TeiOS is preconfigured for development using Visual Studio Code, including build tasks and debugging integration.

#### Setup

1. **Install Extensions:**

   * C/C++ Extension Pack
   * x86 and x86_64 Assembly (syntax highlighting)

2. **Open the project:**

   ```bash
   code tugas-besar-os-teios
   ```

#### Build & Run via VS Code

1. **Build the OS:**

   * Press `Ctrl+Shift+P` → "Tasks: Run Task" → Select **"Build OS"**
   * Or use the shortcut `Ctrl+Shift+B`

2. **Launch QEMU:**

   * Press `Ctrl+Shift+P` → "Tasks: Run Task" → Select **"Launch QEMU"**

3. **Debug the Kernel:**

   * Press `F5` or use **Run > Start Debugging**
   * Select the **"Kernel"** configuration

4. **Stop QEMU:**

   * Press `Ctrl+Shift+P` → "Tasks: Run Task" → Select **"Exit QEMU"**


### QEMU Controls

* `Ctrl+Alt+G` – Release mouse
* `Ctrl+Alt+F` – Toggle fullscreen
* `Ctrl+Alt+2` – Open QEMU monitor console
* `Ctrl+A, X` – Exit QEMU

## Project Structure

```
.
├── README.md
├── Makefile
├── bin
├── other
│   └── grub1
└── src
    ├── cmos.c
    ├── context-switch.s
    ├── disk.c
    ├── ext2.c
    ├── external
    │   └── external-inserter.c
    ├── filesystem
    │   └── syscall_bridge.c
    ├── framebuffer.c
    ├── gdt.c
    ├── header
    │   ├── cmos
    │   │   └── cmos.h
    │   ├── cpu
    │   │   ├── gdt.h
    │   │   ├── idt.h
    │   │   ├── interrupt.h
    │   │   └── portio.h
    │   ├── driver
    │   │   ├── disk.h
    │   │   └── keyboard.h
    │   ├── filesystem
    │   │   ├── ext2.h
    │   │   └── syscall_bridge.h
    │   ├── paging
    │   │   ├── kernel-entrypoint.s
    │   │   ├── paging.c
    │   │   └── paging.h
    │   ├── process
    │   │   ├── process.h
    │   │   ├── scheduler.h
    │   │   └── timer.h
    │   ├── stdlib
    │   │   └── string.h
    │   └── text
    │       └── framebuffer.h
    ├── idt.c
    ├── interrupt.c
    ├── intsetup.s
    ├── kernel.c
    ├── kernel-entrypoint.h
    ├── kernel-entrypoint.s
    ├── keyboard.c
    ├── linker.ld
    ├── menu.lst
    ├── portio.c
    ├── process.c
    ├── scheduler.c
    ├── stdlib
    │   └── string.c
    ├── timer.c
    └── usermode
        ├── cmd
        │   ├── cat.c
        │   ├── cd.c
        │   ├── cp.c
        │   ├── find.c
        │   ├── grep.c
        │   ├── help.c
        │   ├── ls.c
        │   ├── mkdir.c
        │   ├── mv.c
        │   ├── rm.c
        │   ├── user-shell.c
        │   └── user-shell.h
        ├── crt0.s
        ├── lib
        │   ├── stdio.c
        │   ├── stdio.h
        │   ├── stdlib.c
        │   ├── stdlib.h
        │   ├── string.c
        │   └── string.h
        ├── shell
        ├── syscall.c
        ├── syscall.h
        ├── time.c
        ├── time-linker.ld
        └── user-linker.ld
```

## Implemented Features

### Kernel Infrastructure

* Multiboot-compliant kernel entry
* Kernel setup routine for full initialization
* Assembly bootstrap entry (`kernel-entrypoint.s`)
* Custom linker script with 4 KiB section alignment

### Memory Management

* Global Descriptor Table (GDT): null, kernel code, kernel data segments
* GDTR setup using a dedicated loader
* Physical and basic virtual memory layout at the 1 MiB load address

### Interrupt System

* Full 256-entry Interrupt Descriptor Table (IDT)
* PIC remapping and initialization
* Interrupt stubs and C-level handlers
* IRQ masking and acknowledgment

### Input/Output

* **Keyboard Driver:** PS/2 support, scancode mapping, ASCII translation
* **Framebuffer Display:** VGA text mode 80×25, color control, cursor handling
* **Port I/O:** Low-level `in` / `out` instructions

### Standard Library

* Memory helpers: `memset`, `memcpy`, `memcmp`, `memmove`
* Structured header organization

### Development Tooling

* Makefile-based build system targeting i386
* VS Code integration (tasks, debugger, IntelliSense)
* QEMU support with remote debugging
* NASM assembly support

## Contributors

**Group Name:** TeiOS
**Class:** K02

| NIM      | Name                    | GitHub                                                             |
| -------- | ----------------------- | ------------------------------------------------------------------ |
| 13524082 | Zeki Amani              | [https://github.com/Zekiamani1](https://github.com/Zekiamani1)     |
| 13524083 | Dzaki Ahmad Al-Hussainy | [https://github.com/HussainDzaki](https://github.com/HussainDzaki) |
| 13524084 | Muhammad Kimdaro Amin   | [https://github.com/testbored](https://github.com/testbored)       |
| 13524099 | Muhammad Akmal          | [https://github.com/m-akma1](https://github.com/m-akma1)           |

**IF2130 – Operating Systems**
**Semester 1, Academic Year 2025/2026**
**Informatics Engineering – School of Electrical Engineering and Informatics**
**Institut Teknologi Bandung**

---

![hachimi](hachimi.gif)
Hachimi hachimi hachimi
Hachimi wo nameru to
Ashiga ashiga ashiga
Hayakunaru

Hachimi hachimi hachimi
Hachimi wo nameru to

Hachimi hachimi hachimi
Hachimi wo nameru to
