#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdlib.h>

// Define a size large enough to exceed the default 16KiB L1 cache capacity.
// NOTE: Using 128 KiB to force L1/L2 traffic.
#define ARRAY_SIZE (8192) // 32,768 elements for 128KiB (assuming int=4 bytes)
#define STRIDE 8 // Access every 8th element

#define read_csr(reg) ({ unsigned long __tmp; \
		asm volatile ("csrr %0, " #reg : "=r"(__tmp)); \
		__tmp; })

#define write_csr(reg, val) do { \
	unsigned long __tmp = (unsigned long)(val); \
	asm volatile ("csrw " #reg ", %0" :: "r"(__tmp)); \
} while (0)

static void print_u64_hex(uint64_t v)
{
	uint32_t hi = (uint32_t)(v >> 32);
	uint32_t lo = (uint32_t)(v & 0xffffffffu);

	if (hi)
		printf("0x%08x%08x", hi, lo);
	else
		printf("0x%x", lo);
}

static void setup_l1d_counters(void)
{
	// Enable counters
	write_csr(mcountinhibit, 0);
	
	// Set counter 3 for L1D miss
	write_csr(mhpmevent3, 0x202UL);
	write_csr(mhpmcounter3, 0);
	
	// Set counter 4 for L1I miss
	write_csr(mhpmevent4, 0x102UL);
	write_csr(mhpmcounter4, 0);
	
	// Set counter 5 for L1D accesses
	write_csr(mhpmevent5, 0x0e00UL);
	write_csr(mhpmcounter5, 0);
}

// --- RISC-V CSR Definitions for Performance Counters ---
#define read_csr(reg) ({ unsigned long __tmp; \
  asm volatile ("csrr %0, " #reg : "=r"(__tmp)); __tmp; })

#define write_csr(reg, val) ({ \
  asm volatile ("csrw " #reg ", %0" : : "rK"(val)); })

// --- CACHE EVENT IDs (Using established experimental values) ---
// Note: These IDs must be correct for the HPMs to function.
#define EVENT_ID_DCACHE_MISS 0x02 
#define EVENT_ID_DCACHE_ACCESS 0x01 // Commonly maps to all load/store memory requests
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
  uint64_t l1d_miss_before  = read_csr(mhpmcounter3);
  uint64_t l1i_miss_before  = read_csr(mhpmcounter4);
  uint64_t l1d_accesses_before  = read_csr(mhpmcounter5);

  setup_l1d_counters();
  initialize_data();
  
  // --- SETUP HPM COUNTERS ---
  // Program the event registers (mhpmeventX) with the desired event IDs.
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
  // --- CORE WORKLOAD: Strided Read/Write (Loop provided by user) ---
  for (int i = 0; i < ARRAY_SIZE; i += STRIDE) {
    // Strided access: Read data[i] then Write data[i]
    data[i] += 1; 
  }
  // --- END CORE WORKLOAD ---
  uint64_t l1d_miss_after = read_csr(mhpmcounter3);
  uint64_t l1i_miss_after = read_csr(mhpmcounter4);
  uint64_t l1d_accesses_after = read_csr(mhpmcounter5);

  uint64_t l1d_miss = l1d_miss_after - l1d_miss_before;
  uint64_t l1i_miss = l1i_miss_after - l1i_miss_before;
  uint64_t l1d_accesses = l1d_accesses_after - l1d_accesses_before;
  uint64_t l1d_hits = l1d_accesses - l1d_miss;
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
  printf("--- Performance Metrics (Strided Workload) ---\n");
  printf("Total Cycles (mcycle): %lu\n", total_cycles);
  printf("Total Instructions (minstret): %lu\n", total_inst);
  printf("Calculated CPI: %f\n", cpi);

  printf("--- Cache Metrics (L1D) ---\n");
  printf("Total L1D Accesses: %lu\n", total_dcache_access);
  printf("Total L1D Misses: %lu\n", total_dcache_miss);
  printf("L1D Miss Rate: %f\n", miss_rate);
  printf("Final Sum (for verification): %lu\n", sum);
  printf("L1D misses  (mhpmcounter3) = ");
  print_u64_hex(l1d_miss);
  printf("\n");

  printf("L1I misses  (mhpmcounter4) = ");
  print_u64_hex(l1i_miss);
  printf("\n");

  printf("L1D accesses  (mhpmcounter5) = ");
  print_u64_hex(l1d_accesses);
  printf("\n");

  printf("L1D hits = ");
  print_u64_hex(l1d_hits);
  printf("\n");
  printf("--- Simulation Complete ---\n");
    
  // FORCE FLUSH: Ensure all buffered output is sent before exiting
  fflush(stdout); 
  return 0;
}
