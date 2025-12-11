# TeiOS – A Minimal x86 Operating System

![TeiOS Mascot](mascot.jpg)

TeiOS is a minimal yet feature-complete x86 32-bit Protected Mode Operating System built from scratch for the IF2130 Operating Systems course at Institut Teknologi Bandung (2025/2026). Designed to provide hands-on exposure to kernel development, TeiOS demonstrates the fundamentals of low-level systems programming, protected mode operations, hardware control, memory management, and process execution.

## Table of Contents

| Section                                       |
| --------------------------------------------- |
| [Overview](#overview)                         |
| [System Requirements](#system-requirements)   |
| [How to Run](#how-to-run)                     |
| [Repository Structure](#repository-structure) |
| [Implemented Features](#implemented-features) |
| [Contributors](#contributors)                 |

## Overview

TeiOS is engineered as a compact educational operating system that progressively evolves through stages: bootstrapping, memory initialization, interrupt handling, file system integration, user-mode execution, and process scheduling. The system is structured to mirror key design principles found in modern operating systems while ensuring transparency for learning and experimentation.

The OS provides:

* A clean separation between kernel space and user space.
* Modular subsystems (drivers, memory, filesystem, scheduling, syscall interface).
* A user-mode shell with common utilities.
* A filesystem implementation supporting file persistence and directory operations.

This project aims to bridge theoretical OS concepts with real-world implementation by exposing students directly to hardware-level constraints, memory layout considerations, and interface boundaries.

## System Requirements

To build and run TeiOS, install the following tools:

* NASM (assembler)
* GCC with i386 target
* GNU ld
* QEMU (qemu-system-i386)
* GNU Make
* genisoimage
* Optional: GDB
* Host OS: Linux, WSL, or macOS

### Install Dependencies (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install gcc nasm ld-dev qemu-system-x86 make genisoimage
```

## How to Run

### Build and Execute

1. Clone repository:

   ```bash
   git clone https://github.com/labsister23/tugas-besar-os-teios.git
   cd tugas-besar-os-teios
   ```
2. Prepare disk and shell program:

   ```bash
   make disk insert-shell
   ```
3. Build OS:

   ```bash
   make build
   ```
4. Run via QEMU:

   ```bash
   make run
   ```

### Makefile Commands

* `make disk` – Creates storage.bin
* `make insert-shell` – Installs shell into storage
* `make build` – Compiles kernel and builds ISO
* `make run` – Boots OS in QEMU
* `make clean` – Removes build artifacts

### Inserter

To insert file to the `storage.bin`, use this command:
1. Make the inserter and disk:

   ```bash
   make inserter disk
   ```
2. Insert the file to the storage bin

   ```bash
   ./bin/inserter filename.txt 1 ./bin/strorage.bin
   ```

Full use of inserter: `inserter [-f] <file> <parent_inode> <storage.bin>`   


`-f` : replace if the entry already exists

## Repository Structure

Below is the high-level directory structure, followed by subsystem explanations.

```
.
├── README.md
├── Makefile
├── bin
├── other/
│   └── grub1
└── src/
    ├── cmos.c
    ├── context-switch.s
    ├── disk.c
    ├── ext2.c
    ├── external/
    │   └── external-inserter.c
    ├── filesystem/
    │   └── syscall_bridge.c
    ├── framebuffer.c
    ├── gdt.c
    ├── header/
    │   ├── cmos/
    │   │   └── cmos.h
    │   ├── cpu/
    │   │   ├── gdt.h
    │   │   ├── idt.h
    │   │   ├── interrupt.h
    │   │   └── portio.h
    │   ├── driver/
    │   │   ├── disk.h
    │   │   └── keyboard.h
    │   ├── filesystem/
    │   │   ├── ext2.h
    │   │   └── syscall_bridge.h
    │   ├── paging/
    │   │   ├── kernel-entrypoint.s
    │   │   ├── paging.c
    │   │   └── paging.h
    │   ├── process/
    │   │   ├── process.h
    │   │   ├── scheduler.h
    │   │   └── timer.h
    │   ├── stdlib/
    │   │   └── string.h
    │   └── text/
    │       └── framebuffer.h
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
    ├── stdlib/
    │   └── string.c
    ├── timer.c
    └── usermode/
        ├── cmd/
        │   ├── cat.c
        │   ├── cd.c
        │   ├── cp.c
        │   ├── find.c
        │   ├── grep.c
        │   ├── help.c
        │   ├── ls.c
        │   ├── mkdir.c
        │   ├── mv.c
        │   ├── rm.c
        │   ├── user-shell.c
        │   └── user-shell.h
        ├── crt0.s
        ├── lib/
        │   ├── stdio.c
        │   ├── stdio.h
        │   ├── stdlib.c
        │   ├── stdlib.h
        │   ├── string.c
        │   └── string.h
        ├── shell
        ├── syscall.c
        ├── syscall.h
        ├── time.c
        ├── time-linker.ld
        └── user-linker.ld
```

### Subsystem Explanation

#### **1. Bootstrapping & Kernel Entry**

* `kernel-entrypoint.s`, `kernel-entrypoint.h`: Low-level setup executed immediately after GRUB loads the kernel.
* `linker.ld`: Memory layout, section alignment, and load addresses.
* `menu.lst`: GRUB configuration.

#### **2. CPU & Memory Management**

* `gdt.c`, `gdt.h`: Global Descriptor Table setup.
* `idt.c`, `interrupt.c`, `interrupt.h`: IDT, ISR/IRQ handlers.
* `paging.c`, `paging.h`: Paging initialization and page directory/table manipulation.
* `context-switch.s`: Process context switching.
* `cmos.c`, `cmos.h`: CMOS time driver.

#### **3. Device Drivers**

* `disk.c`, `disk.h`: Low-level disk read/write operations.
* `keyboard.c`, `keyboard.h`: PS/2 keyboard driver.
* `framebuffer.c`, `framebuffer.h`: VGA text mode console.
* `portio.c`, `portio.h`: Inline assembly wrappers for I/O ports.

#### **4. Filesystem & Storage**

* `ext2.c`, `ext2.h`: EXT2 filesystem driver.
* `syscall_bridge.c`, `syscall_bridge.h`: Kernel-user filesystem bridge.
* `external-inserter.c`: Helper utility to insert user programs into storage.

#### **5. Process Management & Scheduler**

* `process.c`, `process.h`: Process control block implementation.
* `scheduler.c`, `scheduler.h`: Round-robin scheduler.
* `timer.c`, `timer.h`: PIT timer driver.

#### **6. User Mode & System Calls**

* `usermode/*`: User-level programs, shell, libraries, and startup code.
* `syscall.c`, `syscall.h`: System call table and user-mode wrappers.
* `crt0.s`: User program entry stub.

#### **7. Shell and Commands**

Includes built-in utilities:

* `ls`, `cd`, `cat`, `cp`, `mv`, `rm`, `mkdir`, `grep`, `find`, `help`
* `user-shell.c`: Main shell implementation.

## Implemented Features

### **Kernel Infrastructure**

* Fully custom 32-bit multiboot kernel
* Structured initialization pipeline (GDT → IDT → paging → drivers → scheduler)
* Modular architecture for easy extension

### **Memory Management**

* GDT with separate code/data segments
* IDT with full interrupt handling and PIC remapping
* Basic paging and virtual memory foundations
* Kernel heap (if implemented later)

### **Device Drivers**

* PS/2 keyboard driver with ASCII translation
* VGA text-mode framebuffer with cursor control
* Disk driver supporting sector reads, storage abstraction

### **Filesystem**

* EXT2-like filesystem driver
* File and directory CRUD operations
* Support for nested directories
* System call bridge enabling user-mode filesystem access

### **Process & Scheduling**

* Process Control Blocks (PCB)
* Cooperative/round-robin scheduler
* Timer-driven preemption
* Context switching via inline assembly

### **User Mode Environment**

* Dedicated user-space memory layout
* Basic C runtime (startup routines, stdlib subset)
* System call interface for filesystem, I/O, time
* User-mode shell supporting multiple commands

### **Shell Capabilities**

* File navigation and manipulation
* Pattern searching (grep)
* Directory search (find)
* Help interface
* Expandable command subsystem

### **Developer Experience**

* Clean Makefile workflow
* VS Code integration with debugging tasks
* QEMU-based emulation with GDB support
* Organized modular directory structure

## Contributors

**Group Name:** TeiOS
**Class:** K02

| NIM      | Name                    | GitHub                                                             |
| -------- | ----------------------- | ------------------------------------------------------------------ |
| 13524082 | Zeki Amani              | [https://github.com/Zekiamani1](https://github.com/Zekiamani1)     |
| 13524083 | Dzaki Ahmad Al-Hussainy | [https://github.com/HussainDzaki](https://github.com/HussainDzaki) |
| 13524084 | Muhammad Kimdaro Amin   | [https://github.com/testbored](https://github.com/testbored)       |
| 13524099 | Muhammad Akmal          | [https://github.com/m-akma1](https://github.com/m-akma1)           |

**IF2130 - Operating Systems**  
**Semester 1 Academic Year 2025/2026**  
**Informatics Engineering, STEI ITB**  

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
