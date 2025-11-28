# Hypervisor-101

![Platform](https://img.shields.io/badge/platform-macOS%20(Apple%20Silicon)-lightgrey)
![Language](https://img.shields.io/badge/language-C%2B%2B17%20%7C%20ARM64%20Assembly-blue)
![License](https://img.shields.io/badge/license-MIT-green)
![Status](https://img.shields.io/badge/status-stable-success)

**Hypervisor-101** is a lightweight, Type-2 hypervisor built from scratch on macOS using Apple's `Hypervisor.framework`. It demonstrates low-level systems programming by booting a bare-metal ARM64 guest kernel that directly interacts with virtualized hardware.

> **Note**: This project is designed for **Apple Silicon (M1/M2/M3)** machines.

---

## Features

- **Minimal Footprint**: <200 lines of C++ core logic.
- **Bare-Metal Guest**: Boots a custom 59-line ARM64 assembly kernel.
- **Custom Loader**: Loads raw binary files directly into Guest Physical Address space.
- **MMIO Emulation**: Implements a trap-and-emulate UART device for "Hello World" output.
- **Exception Handling**: Manually decodes ARM64 `ESR_EL1` syndromes to handle VM exits.
- **High Performance**: <100ms initialization time and microsecond-level trap latency.

---

## Architecture

The hypervisor runs in userspace (EL0) but manages a VM at EL1. It intercepts sensitive instructions and memory accesses from the guest.

```mermaid
graph TD
    subgraph Host [macOS Host (EL0)]
        H[Hypervisor-101 Process]
        H -->|hv_vm_create| VM[Virtual Machine]
        H -->|hv_vcpu_run| vCPU[Virtual CPU]
        H -->|mmap| RAM[Guest Memory (64MB)]
    end

    subgraph Guest [Guest VM (EL1)]
        K[Bare-Metal Kernel]
        K -->|Write 0x09000000| MMIO[MMIO Trap]
    end

    MMIO -.->|HV_EXIT_REASON_EXCEPTION| H
    H -->|Decode Syndrome| UART[UART Emulation]
    UART -->|std::cout| Output[Terminal Output]
```

---

## Getting Started

### Prerequisites
- macOS with Apple Silicon (M1/M2/M3).
- Xcode Command Line Tools (`xcode-select --install`).
- Python 3 (for binary extraction).

### Build & Run

1.  **Clone the repository**:
    ```bash
    git clone https://github.com/rohit-mhatre/hypervisor-101.git
    cd hypervisor-101
    ```

2.  **Compile the Hypervisor and Guest Kernel**:
    ```bash
    make
    ```
    *This will compile `main.cpp`, assemble `guest/kernel.S`, link it, and extract the raw binary.*

3.  **Run the Hypervisor**:
    ```bash
    ./hypervisor
    ```

### Expected Output
```text
Success: VM created successfully!
Success: Mapped 64MB at 0x0
Loaded 108 bytes from guest.bin
Success: vCPU created
Success: Registers initialized (PC=0x0, CPSR=0x3c5)
Starting vCPU...
Hello World
```

---

## Technical Deep Dive

### 1. Memory Management
We allocate 64MB of page-aligned memory in the host process and map it into the guest's IPA (Intermediate Physical Address) space at `0x0` using `hv_vm_map`. This serves as the guest's RAM.

### 2. The Guest Kernel
The guest is a raw binary (no ELF/Mach-O headers) written in ARM64 assembly. It performs a simple task: write "Hello World" to a specific memory address (`0x09000000`).

```assembly
mov x1, #0x09000000
mov w0, #'H'
strb w0, [x1]  ; Triggers MMIO trap
```

### 3. MMIO Trap & Emulate
Since `0x09000000` is not mapped to RAM, the CPU generates a **Data Abort** exception. The hypervisor catches this exit (`HV_EXIT_REASON_EXCEPTION`) and inspects the `ESR_EL1` (Exception Syndrome Register).

We decode the syndrome to find:
- **EC (Exception Class)**: `0x24` (Data Abort from Lower EL).
- **Rt (Target Register)**: The register containing the data written by the guest.
- **WnR (Write not Read)**: Confirming it's a write operation.

We then read the guest's register value and print the character to stdout, emulating a UART device.

---

## Project Structure

```
hypervisor-101/
├── src/
│   └── main.cpp            # Hypervisor core logic (VMM)
├── guest/
│   └── kernel.S            # Bare-metal ARM64 assembly kernel
├── tools/
│   └── extract_bin.py      # Utility to extract raw binary from Mach-O
├── Makefile                # Automated build system
├── entitlements.plist      # macOS Hypervisor entitlements
└── PROJECT_REPORT.md       # Detailed technical report & metrics
```

---

## Future Roadmap

- [ ] **VirtIO Support**: Implement virtio-blk for disk I/O.
- [ ] **Multi-Core Support**: Boot multiple vCPUs (SMP).
- [ ] **Linux Boot**: Load a minimal Linux kernel (Image + Device Tree).
- [ ] **GDB Stub**: Implement a GDB server for debugging the guest.

---

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

*Built by Rohit using C++.*
