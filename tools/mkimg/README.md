# mkimg

Build a FAT12/16/32 filesystem image from a host directory.  This keeps the
original `tools/mkimg` workflow and uses the official `dosfstools` and `mtools`
programs.

```sh
tools/mkimg/mkimg --size 32M --source ./rootfs --output build/rootfs.img
tools/mkimg/mkimg --size 8M --output build/empty.img
```

Dependencies: `dosfstools`, `mtools` (Ubuntu packages of the same names).
