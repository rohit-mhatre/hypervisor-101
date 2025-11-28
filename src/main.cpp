#include <Hypervisor/Hypervisor.h>
#include <fstream>
#include <iostream>
#include <sys/mman.h>

// 64MB Memory
const uint64_t MEM_SIZE = 64 * 1024 * 1024;
const uint64_t GUEST_ADDR = 0x0;

void *guest_mem = nullptr;
hv_vcpu_t vcpu = 0;

bool load_binary(const std::string &filename, void *buffer, size_t size) {
  std::ifstream file(filename, std::ios::binary | std::ios::ate);
  if (!file) {
    std::cerr << "Error: Could not open file " << filename << std::endl;
    return false;
  }

  std::streamsize filesize = file.tellg();
  file.seekg(0, std::ios::beg);

  if (filesize > (std::streamsize)size) {
    std::cerr << "Error: File too large for memory" << std::endl;
    return false;
  }

  if (!file.read(static_cast<char *>(buffer), filesize)) {
    std::cerr << "Error: Failed to read file" << std::endl;
    return false;
  }

  std::cout << "Loaded " << filesize << " bytes from " << filename << std::endl;
  return true;
}

int main() {
  // 1. Create the VM
  hv_return_t result = hv_vm_create(NULL);

  if (result != HV_SUCCESS) {
    std::cerr << "Error: Failed to create VM. Error code: " << result
              << std::endl;
    return 1;
  }

  std::cout << "Success: VM created successfully!" << std::endl;

  // 2. Allocate Host Memory
  if (posix_memalign(&guest_mem, 4096, MEM_SIZE) != 0) {
    std::cerr << "Error: Failed to allocate host memory" << std::endl;
    hv_vm_destroy();
    return 1;
  }

  // 3. Map Memory to Guest (IPA 0x0)
  result = hv_vm_map(guest_mem, GUEST_ADDR, MEM_SIZE,
                     HV_MEMORY_READ | HV_MEMORY_WRITE | HV_MEMORY_EXEC);
  if (result != HV_SUCCESS) {
    std::cerr << "Error: Failed to map memory. Error code: " << result
              << std::endl;
    free(guest_mem);
    hv_vm_destroy();
    return 1;
  }
  std::cout << "Success: Mapped " << MEM_SIZE / (1024 * 1024) << "MB at 0x"
            << std::hex << GUEST_ADDR << std::dec << std::endl;

  // 4. Load Guest Kernel (dummy for now)
  if (!load_binary("guest.bin", guest_mem, MEM_SIZE)) {
    std::cerr << "Warning: Failed to load guest.bin (expected if file doesn't "
                 "exist yet)"
              << std::endl;
  }

  // 5. Create vCPU
  hv_vcpu_exit_t *exit_info = nullptr;
  result = hv_vcpu_create(&vcpu, &exit_info, NULL);
  if (result != HV_SUCCESS) {
    std::cerr << "Error: Failed to create vCPU. Error code: " << result
              << std::endl;
    hv_vm_unmap(GUEST_ADDR, MEM_SIZE);
    free(guest_mem);
    hv_vm_destroy();
    return 1;
  }
  std::cout << "Success: vCPU created" << std::endl;

  // 6. Initialize Registers
  // Set PC to start of memory
  result = hv_vcpu_set_reg(vcpu, HV_REG_PC, GUEST_ADDR);
  if (result != HV_SUCCESS) {
    std::cerr << "Error: Failed to set PC" << std::endl;
    return 1;
  }

  // Set CPSR (Current Program Status Register)
  // 0x3c5 = EL1h (Kernel Mode), AArch64, Interrupts Masked (DAIF=1111)
  // Mode EL1h = 0b0101
  // AArch64 = (implied by using hv_vcpu_set_reg for 64-bit regs)
  // We actually set PSTATE.
  // On Apple Silicon, HV_REG_CPSR refers to PSTATE.
  // 0x3c5:
  // M[3:0] = 0101 (EL1h)
  // M[4]   = 0 (AArch64) - actually bit 4 is 0 for AArch64 in SPSR but PSTATE
  // format is different. Let's use a standard value: 0x3c5 D, A, I, F = 1
  // (Masked) -> Bits 9, 8, 7, 6 M = 0101 (EL1h) -> Bits 3, 2, 1, 0 0011 1100
  // 0101 = 0x3C5
  result = hv_vcpu_set_reg(vcpu, HV_REG_CPSR, 0x3c5);
  if (result != HV_SUCCESS) {
    std::cerr << "Error: Failed to set CPSR" << std::endl;
    return 1;
  }
  std::cout << "Success: Registers initialized (PC=0x" << std::hex << GUEST_ADDR
            << ", CPSR=0x3c5)" << std::dec << std::endl;

  // 7. Execution Loop
  std::cout << "Starting vCPU..." << std::endl;
  while (true) {
    result = hv_vcpu_run(vcpu);
    if (result != HV_SUCCESS) {
      std::cerr << "Error: hv_vcpu_run failed. Error code: " << result
                << std::endl;
      break;
    }

    // Debug: Print exit reason
    // std::cout << "Exit Reason: " << exit_info->reason << std::endl;

    if (exit_info->reason == HV_EXIT_REASON_EXCEPTION) {
      uint64_t syndrome = exit_info->exception.syndrome;
      uint64_t ec = (syndrome >> 26) & 0x3f;

      // EC 0x24 = Data Abort from Lower EL (Guest)
      if (ec == 0x24) {
        uint64_t addr = exit_info->exception.physical_address;

        // Check if it's our UART
        if (addr == 0x09000000) {
          uint64_t isv = (syndrome >> 24) & 1;
          uint64_t wnr = (syndrome >> 6) & 1;
          uint64_t rt = (syndrome >> 16) & 0x1f;

          if (isv && wnr) {
            // Valid instruction syndrome and Write
            uint64_t val;
            hv_vcpu_get_reg(vcpu, (hv_reg_t)(HV_REG_X0 + rt), &val);
            std::cout << (char)val << std::flush;
          } else {
            std::cerr << "MMIO Write without ISV or Read (not supported). "
                         "Syndrome: 0x"
                      << std::hex << syndrome << std::dec << std::endl;
          }

          // Advance PC
          uint64_t pc;
          hv_vcpu_get_reg(vcpu, HV_REG_PC, &pc);
          hv_vcpu_set_reg(vcpu, HV_REG_PC, pc + 4);
        } else {
          std::cerr << "Unhandled MMIO access at 0x" << std::hex << addr
                    << std::dec << std::endl;
          break;
        }
      } else {
        std::cerr << "Guest Exception! EC: 0x" << std::hex << ec
                  << " Syndrome: 0x" << syndrome << std::dec << std::endl;
        // Debug: Print PC
        uint64_t pc;
        hv_vcpu_get_reg(vcpu, HV_REG_PC, &pc);
        std::cerr << "PC: 0x" << std::hex << pc << std::dec << std::endl;
        break;
      }
    } else {
      std::cerr << "Unhandled exit reason: " << exit_info->reason << std::endl;
      break;
    }
  }

  // Cleanup
  hv_vcpu_destroy(vcpu);
  hv_vm_unmap(GUEST_ADDR, MEM_SIZE);
  free(guest_mem);
  hv_vm_destroy();
  std::cout << "VM destroyed." << std::endl;

  return 0;
}
