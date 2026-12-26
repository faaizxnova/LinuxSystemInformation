# Linux System Information Tool

A modular Linux system-monitoring utility written in **C**. It collects information exposed by the Linux kernel and presents it in a structured terminal report.

The project is a practical exploration of Linux systems programming, including the `/proc` and `/sys` virtual filesystems, filesystem statistics, process discovery, and dynamic memory management.

## Features

| Area | Information collected | Main Linux interface |
|---|---|---|
| CPU | Processor model, vendor, logical processor information and clock data | `/proc/cpuinfo` |
| Memory | Total, free and available RAM, buffers, cache and swap | `/proc/meminfo` |
| Storage | Model, capacity, sector count and block sizes for a supported mounted block device; filesystem usage for the selected mount | `/sys/block`, `/proc/mounts`, `statvfs()` |
| Block devices | Device names can be listed through the block-device module API; this listing is not part of the default report | `/sys/block` |
| Partitions | Discovered partitions and their metadata | `/sys/block` |
| Filesystems | Mounted filesystem sources, mount points, types and usage | `/proc/mounts`, `statvfs()` |
| Processing | System uptime, load averages, CPU statistics, process information and top memory-consuming processes | `/proc/uptime`, `/proc/loadavg`, `/proc/stat`, `/proc/[pid]/` |
| Firmware | BIOS, system, motherboard and chassis information | `/sys/class/dmi/id/` |

The report is divided into sections and ends with `REPORT COMPLETED` when display generation finishes. Module failures are reported in their respective sections; they do not by themselves prevent the report from completing.

## Project structure

```text
linux-system-info/
├── include/
│   ├── block_device.h
│   ├── cpu.h
│   ├── display.h
│   ├── filesystem.h
│   ├── firmware.h
│   ├── memory.h
│   ├── partition.h
│   ├── processing.h
│   ├── storage.h
│   └── system_info.h
├── src/
│   ├── block_device.c
│   ├── cpu.c
│   ├── display.c
│   ├── filesystem.c
│   ├── firmware.c
│   ├── main.c
│   ├── memory.c
│   ├── partition.c
│   ├── processing.c
│   ├── storage.c
│   └── system_info.c
├── build/                 # Generated object files and executable
├── Makefile
└── README.md
```

### Module responsibilities

- **CPU and memory:** Read and parse processor and memory information.
- **Block devices and partitions:** List block-device directories through the block-device API and retrieve partition metadata from sysfs. The default integration collects partition metadata but does not invoke the standalone listing function.
- **Storage and filesystems:** Prefer the root mount when it is backed by a discoverable `/dev` block device with the required sysfs attributes; otherwise use the first supported mounted block filesystem. Collect usage for mounted filesystems independently.
- **Processing:** Read uptime, load averages and CPU statistics; enumerate processes and identify the top memory consumers.
- **Firmware:** Read firmware and system identification fields exposed through DMI sysfs.
- **System information:** Coordinate collection across the individual modules and manage collected data.
- **Display:** Format the collected information as a terminal report.
- **Main:** Start collection, display the report and release allocated resources.

## Requirements

- Linux operating system
- GCC
- GNU Make
- Standard C library and Linux system interfaces

The project is compiled as C11 with these warning and optimization flags:

```text
-std=c11 -Wall -Wextra -Werror -O2
```

## Build

Open a terminal in the project root directory and run:

```bash
make
```

The Makefile compiles the source files into object files in `build/`, tracks included headers so dependent objects rebuild after header edits, and links the executable at:

```text
build/linux-system-info
```

To remove generated object files and the executable:

```bash
make clean
```

## Run

From the project root:

```bash
./build/linux-system-info
```

The program reads information from Linux kernel-provided interfaces. Some firmware or hardware fields may be unavailable on particular machines or restricted by system permissions. Use elevated privileges only if a specific field requires it; normal execution should be preferred.

## Understanding the data sources

### `/proc`

`/proc` is a kernel-provided virtual filesystem. Files such as `/proc/cpuinfo`, `/proc/meminfo`, `/proc/uptime` and `/proc/loadavg` expose information about the running system. Process directories under `/proc/` expose information about individual processes.

### `/sys`

`/sys` is the sysfs virtual filesystem. It exposes structured information about devices, block storage, partitions and firmware attributes.

### Filesystem statistics

The program uses filesystem interfaces such as `statvfs()` to obtain capacity and usage information for mounted filesystems. Filesystem capacity and physical-device capacity describe different layers, so their values do not necessarily match.

## Notes and limitations

- Reported values are snapshots and can change while the system is running.
- Hardware, kernel version, drivers and permissions affect which fields are available.
- Storage collection requires a mounted source under `/dev`, a corresponding block device or discovered partition, and sysfs model, size, and block-size attributes. Device-mapper, virtual, overlay, or other non-direct sources may not expose those attributes and can be reported unavailable.
- CPU records are allocated dynamically from the processor entries exposed by `/proc/cpuinfo`; no fixed processor count is assumed.
- CPU field parsing expects `processor`, `vendor_id`, `model name`, and `cpu MHz` entries. Architectures with a different `/proc/cpuinfo` layout may report CPU information unavailable.
- A mounted filesystem's capacity is not necessarily the same as the total capacity of its underlying physical device.
- Linux load averages and process-directory counts represent different measurements: load averages account for schedulable tasks, while a `/proc` directory scan identifies process IDs.
- Virtual memory size is a process address-space measurement; it is not the same as resident physical memory (RSS).
- Device names and available firmware attributes vary between systems.

## Project status

The modular collection, integration and reporting implementation is complete. The project builds with the strict C11 flags above and has been run under AddressSanitizer and UndefinedBehaviorSanitizer. Storage reporting remains unavailable for some virtual or indirect mount sources that do not expose the sysfs attributes used by this implementation.

## Learning objectives

This project provides hands-on experience with:

- Linux virtual filesystems (`/proc` and `/sys`)
- C file I/O and parsing
- Linux filesystem and process interfaces
- Hardware and partition discovery
- Structures, pointers and dynamic memory allocation
- Modular C program design
- Build automation with Make

## License

Add a license before distributing or publishing this project. Until a license is selected, all rights remain with the copyright holder.
