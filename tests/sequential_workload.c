#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdlib.h>

// Define a size large enough to exceed the default 16KiB L1 cache capacity.
// NOTE: 1000 * 4 bytes (4 KiB) is small and will likely fit entirely in L1.
#define ARRAY_SIZE (131072) 

// --- RISC-V CSR Definitions for Performance Counters ---
#define read_csr(reg) ({ unsigned long __tmp; \
  asm volatile ("csrr %0, " #reg : "=r"(__tmp)); __tmp; })

#define write_csr(reg, val) ({ \
  asm volatile ("csrw " #reg ", %0" : : "rK"(val)); })

// --- CACHE EVENT IDs (These are still placeholders!) ---
// NOTE: We rely on the assembler recognizing the symbolic names now.
#define EVENT_ID_DCACHE_MISS 0x02 
#define EVENT_ID_DCACHE_ACCESS 0x08
// --------------------------------------------------------

int data[ARRAY_SIZE];
long sum = 0;

// Initialize all data points to ensure deterministic cache fills
void initialize_data() {
    for (int i = 0; i < ARRAY_SIZE; i++) {
        data[i] = i % 256; 
    }
}

int main() {
  uint64_t start_cycles, end_cycles;
  uint64_t start_inst, end_inst;
  uint64_t start_dcache_miss, end_dcache_miss;
  uint64_t start_dcache_access, end_dcache_access;

  initialize_data();
  
  // --- SETUP HPM COUNTERS ---
  // Program the event registers (mhpmeventX) with the desired event IDs.
  // We use the symbolic names found in encoding.h as strings: mhpmevent3, mhpmevent4
  write_csr(mhpmevent3, EVENT_ID_DCACHE_MISS);
  write_csr(mhpmevent4, EVENT_ID_DCACHE_ACCESS);

  // 1. --- START PERFORMANCE MEASUREMENT ---
    
  // Clear the standard counters (mcycle, minstret)
  write_csr(mcycle, 0);
  write_csr(minstret, 0);
    
  // Clear the HPM counters (mhpmcounter3, mhpmcounter4)
  write_csr(mhpmcounter3, 0); 
  write_csr(mhpmcounter4, 0);

  // Read the *current* zero values to start measurement
  start_cycles = read_csr(mcycle);
  start_inst = read_csr(minstret);
  start_dcache_miss = read_csr(mhpmcounter3);
  start_dcache_access = read_csr(mhpmcounter4);

  printf("start\n");
  // --- CORE WORKLOAD: Sequential Read/Write ---
  for (int i = 0; i < ARRAY_SIZE; i++) {
    sum += data[i];
  }
  // --- END CORE WORKLOAD ---
  printf("done\n");
  
  // 3. --- END PERFORMANCE MEASUREMENT ---
  end_cycles = read_csr(mcycle);
  end_inst = read_csr(minstret);
  end_dcache_miss = read_csr(mhpmcounter3);
  end_dcache_access = read_csr(mhpmcounter4);

  // Calculate elapsed time and instruction count
  uint64_t total_cycles = end_cycles - start_cycles;
  uint64_t total_inst = end_inst - start_inst;
  uint64_t total_dcache_miss = end_dcache_miss - start_dcache_miss;
  uint64_t total_dcache_access = end_dcache_access - start_dcache_access;
    
  // Calculate CPI and Miss Rate
  double cpi = (total_inst > 0) ? (double)total_cycles / total_inst : 0.0;
  double miss_rate = (total_dcache_access > 0) ? (double)total_dcache_miss / total_dcache_access : 0.0;


  // Output Results
  printf("--- Performance Metrics (Sequential Workload) ---\n");
  printf("Total Cycles (mcycle): %lu\n", total_cycles);
  printf("Total Instructions (minstret): %lu\n", total_inst);
  printf("Calculated CPI: %f\n", cpi);

  printf("--- Cache Metrics (L1D) ---\n");
  printf("Total L1D Accesses: %lu\n", total_dcache_access);
  printf("Total L1D Misses: %lu\n", total_dcache_miss);
  printf("L1D Miss Rate: %f\n", miss_rate);
  printf("Final Sum (for verification): %lu\n", sum);
  printf("--- Simulation Complete ---\n");
    
  // FORCE FLUSH: Ensure all buffered output is sent before exiting
  fflush(stdout); 
  return 0;
}
