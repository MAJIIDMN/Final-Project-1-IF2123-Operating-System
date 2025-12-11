<p align="center" style="width=100%;">
  <img src="mascot.gif" width="100%" alt="Mahiru-chan >///<">
</p>

# ROSE

Tugas Besar IF2130 Sistem Operasi - 2025/2026

## Authors

| NIM      | Nama Anggota             |
| -------- | ------------------------ |
| 13524006 | Gabriella Botimada Lubis |
| 13524008 | Agatha Tatianingseto     |
| 13524028 | Muhammad Nur Majiid      |
| 13524033 | Ray Owen Martin          |
| 13524034 | Jason Edward Salim       |

## Menjalankan Program

0. Buka repository ini
1. Update WSL

   ```
   sudo apt update
   sudo apt install -y nasm gcc qemu-system-x86 make genisoimage gdb
   ```

2. Build & jalankan kernel dengan perintah berikut

   ```
   make build
   make disk
   make insert-shell
   make insert-clock
   make insert-badapple
   make run
   ```

## Daftar Isi

- `src/` — kode sumber utama
  - `src/cpu/`
  - `src/driver/`
  - `src/filesystem/`
  - `src/memory/`
  - `src/shell/`
  - `src/stdlib/`
  - `src/text/`
- `src/header/` — header untuk seluruh modul
- `bin/` — output build (kernel, image, tools)
- `other/` — aset tambahan (mis. grub1)
- `.github/`, `.kit/`, `.vscode/` — konfigurasi tambahan

## Fitur 

| No  | Fitur Wajib                      |
| --- | -------------------------------- |
| 1   | Framebuffer, Interrupt, Driver   |
| 2   | File System EXT2                 |
| 3   | Paging, User Mode, Shell         |
| 4   | Process, Scheduler, Multitasking |

Fitur Bonus: grep, touch, badapple, welcome screen (ascii art)



## 💻 Shell Commands 

| Command | Fungsi |
|---------|--------|
| `cd` | Change directory | 
| `ls` | List directory contents |
| `mkdir` | Create directory |
| `cat` | Display file contents |
| `cp` | Copy files |
| `mv` | Move/rename files |
| `rm` | Remove files/directories |
| `find` | Search for files |
| `exec` | Execute program |
| `ps` | List running processes |
| `kill` | Terminate process |
