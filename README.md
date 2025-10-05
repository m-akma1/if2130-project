# TeiOS - Sistem Operasi Sederhana

![Maskot TeiOS](mascot.jpg)

**TeiOS** adalah sistem operasi sederhana berbasis x86 yang dikembangkan sebagai bagian dari Tugas Besar IF2130 - Sistem Operasi ITB 2025/2026. 

## 👥 Anggota Kelompok

**Nama Kelompok:** TeiOS

| NIM | Nama |
|-----|------|
| 13524082 | Zeki Amani |
| 13524083 | Dzaki Ahmad Al-Hussainy |
| 13524084 | Muhammad Kimdaro Amin |
| 13524099 | Muhammad Akmal |

## 📑 Daftar Isi

- [👥 Anggota Kelompok](#-anggota-kelompok)
- [📑 Daftar Isi](#-daftar-isi)
- [🔧 Prasyarat Sistem](#-prasyarat-sistem)
- [🚀 Cara Menjalankan](#-cara-menjalankan)
- [✅ Fitur yang Telah Dibuat](#-fitur-yang-telah-dibuat)


## 🔧 Prasyarat Sistem

Untuk menjalankan TeiOS, Anda memerlukan:

- **Compiler C**: GCC dengan dukungan target i386
- **Assembler**: NASM (Netwide Assembler)
- **Linker**: GNU LD
- **Emulator**: QEMU (qemu-system-i386)
- **Build Tools**: GNU Make
- **ISO Generator**: genisoimage
- **Sistem Operasi Host**: Linux/WSL/macOS

### Instalasi Dependencies (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install gcc nasm ld-dev qemu-system-x86 make genisoimage
```

## 🚀 Cara Menjalankan

### Build dan Run

1. **Clone repository:**
   ```bash
   git clone https://github.com/labsister23/tugas-besar-os-teios.git
   cd tugas-besar-os-teios
   ```

2. **Build sistem operasi:**
   ```bash
   make build
   ```

3. **Jalankan dengan QEMU:**
   ```bash
   make run
   ```

### Perintah Build Tersedia

- `make build` - Kompilasi kernel dan buat file ISO
- `make run` - Build dan jalankan OS di QEMU
- `make clean` - Bersihkan file build
- `make kernel` - Kompilasi kernel saja
- `make iso` - Buat file ISO bootable

### Menggunakan VS Code

TeiOS sudah dikonfigurasi untuk development menggunakan Visual Studio Code dengan tasks dan debugging support.

#### Setup VS Code

1. **Install VS Code Extensions:**
   ```
   - C/C++ Extension Pack
   - x86 and x86_64 Assembly (untuk syntax highlighting)
   ```

2. **Buka project di VS Code:**
   ```bash
   code tugas-besar-os-teios
   ```

#### Build & Run dengan VS Code

1. **Build OS:**
   - Tekan `Ctrl+Shift+P` → ketik "Tasks: Run Task"
   - Pilih **"Build OS"**
   - Atau gunakan shortcut `Ctrl+Shift+B`

2. **Launch QEMU:**
   - Tekan `Ctrl+Shift+P` → ketik "Tasks: Run Task"
   - Pilih **"Launch QEMU"**
   - QEMU akan menjalankan OS dengan debugger support

3. **Debug Kernel:**
   - Tekan `F5` atau pilih **"Run > Start Debugging"**
   - Pilih configuration **"Kernel"**
   - Debugger akan terhubung ke QEMU melalui GDB

4. **Stop QEMU:**
   - Tekan `Ctrl+Shift+P` → ketik "Tasks: Run Task"  
   - Pilih **"Exit QEMU"**

#### VS Code Features

- **IntelliSense**: Autocomplete untuk C/Assembly code
- **Error Detection**: Real-time error highlighting
- **Integrated Terminal**: Build dan run commands
- **Debug Support**: Breakpoints, variable inspection, step debugging
- **Task Runner**: Automated build dan launch process

### QEMU Controls

- **Ctrl+Alt+G** - Lepas mouse dari QEMU
- **Ctrl+Alt+F** - Toggle fullscreen
- **Ctrl+Alt+2** - Monitor console
- **Ctrl+A, X** - Keluar dari QEMU

## ✅ Fitur yang Telah Dibuat

**Kernel Dasar:**
- **Multiboot Header**: Kernel entry point sesuai Multiboot specification
- **Kernel Setup Function**: `kernel_setup()` dengan infinite loop
- **Assembly Entry Point**: `kernel-entrypoint.s` untuk bootstrap
- **Custom Linker Script**: Memory layout dengan section alignment 4KB

**Memory Management:**
- **GDT (Global Descriptor Table)**: 
  - Null descriptor (required)
  - Kernel code segment (executable, ring 0)
  - Kernel data segment (writable, ring 0)
  - GDTR setup dengan `load_gdt()` function
- **Basic Memory Layout**: Load address di 0x00100000 (1MB)

**Standard Library:**
- **String Operations**: `memset()`, `memcpy()`, `memcmp()`, `memmove()`
- **Header Structure**: Modular header organization

**Development Environment:**
- **Build System**: Makefile dengan cross-compilation ke i386
- **VS Code Integration**: Tasks, debugging, dan IntelliSense
- **QEMU Support**: Emulation dengan remote debugging via GDB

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

