# Linux System Information Tool

This tree is a source migration of the original `fetch.c`. The original file remains at the workspace root as the migration reference.

## Build

Run `make` to compile with GCC and the requested C11 warning flags. Run `make clean` to remove generated objects and the executable.

## Migration audit

### Structures

- `cpu_info_t` → `include/cpu.h`
- `mem_info_t` → `include/memory.h`
- `storage_info_t` → `include/storage.h`
- `mount_info_t` → `include/filesystem.h`
- `partition_info_t` → `include/partition.h`

Each structure definition appears in one header.

### Functions

- `get_cpu_info`, `displayInfoCPU` → `src/cpu.c`
- `get_mem_info`, `displayInfoMemory` → `src/memory.c`
- `read_sysblock_info`, `is_partition`, `discover_block_devices` → `src/block_device.c`
- `read_sys_ull`, `read_partition_metadata`, `get_partition_info` → `src/partition.c`
- `get_mount_info` → `src/filesystem.c`
- `get_storage_info`, `displayInfoStorage` → `src/storage.c`
- `main` → `src/main.c`

There are no duplicate function definitions. The original `displayInfoCPU`, `displayInfoMemory`, and `displayInfoStorage` stay with their mapped modules; `display.c` is empty.

### Modules without existing implementations

`processing.c`, `firmware.c`, `display.c`, and `system_info.c` contain only their corresponding header include. Their headers have include guards and no invented APIs.

### Existing issues retained

- `main` declares `value` but only references it in commented-out code. With `-Werror`, this prevents the full build.
- `get_cpu_info`, `get_mem_info`, and `read_sys_ull` do not close their opened files on all paths; `get_cpu_info` and `get_mem_info` also return success when their input files end before all expected records are read.
- `read_sys_ull` does not check whether `fopen` succeeded before calling `fgets`; parse and range errors are printed without returning failure.
- `get_storage_info` has early error returns for block-size reads that bypass its cleanup block.
- `main` ignores the return values from the information collection functions.
- CPU and memory display calls in `main` remain commented out, as in the source.

These behaviors were not changed during migration.

### Compilation result

The complete `make` was attempted with `gcc -std=c11 -Wall -Wextra -Werror -O2`. Compilation stops at `src/main.c:6`: `value` is set but unused (`-Werror=unused-variable`). All other source files compile individually with the requested flags. The full executable was not produced.

### Preservation notes

Function bodies were moved from `fetch.c` without logic edits. Changes made for modular compilation are limited to file placement, corresponding declarations and headers, required includes (including `_DEFAULT_SOURCE` for GNU/Linux interfaces), and the Makefile.
