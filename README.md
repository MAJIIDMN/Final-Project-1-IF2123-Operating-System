<p align="center" style="width=100%;">
  <img src="mascot.gif" width="100%" alt="Mahiru-chan >///<">
</p>

# Tugas Besar IF2130 Sistem Operasi - 2025/2026

## ROSE

| NIM      | Nama Anggota             |
| -------- | ------------------------ |
| 13524006 | Gabriella Botimada Lubis |
| 13524008 | Agatha Tatianingseto     |
| 13524028 | Muhammad Nur Majiid      |
| 13524033 | Ray Owen Martin          |
| 13524034 | Jason Edward Salim       |

## Menjalankan Program

0. Buka repository ini
1. Update WSL kalian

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
make run
```

<!-- make insert-clock -->
<!-- && qemu-system-i386 -s -drive file=bin/storage.bin,format=raw,if=ide,index=0,media=disk -cdrom bin/ROSE.iso -boot d -m 32 -->

- Daftar Isi
- Fitur yang Dibuat
