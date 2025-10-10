#include <stdint.h>
#include <stdio.h> 

// --- RISC-V CSR Definitions for Performance Counters ---

// These standard CSR access macros use the C stringification operator (#reg)
// which requires 'reg' to be the symbolic name recognized by the assembler 
// (e.g., mcycle, minstret), not a C numeric macro (e.g., 0xB00).
#define read_csr(reg) ({ unsigned long __tmp; \
  asm volatile ("csrr %0, " #reg : "=r"(__tmp)); __tmp; })

#define write_csr(reg, val) ({ \
  asm volatile ("csrw " #reg ", %0" : : "rK"(val)); })

// --------------------------------------------------------

#define N_TAPS 15
#define N_SAMPLES 1000

// FIR Filter Coefficients (Taps)
// These are simple coefficients for demonstration
int16_t taps[N_TAPS] = {
    1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 1
};

// Input Signal (Random/Placeholder data)
int16_t input_signal[N_SAMPLES];

// Output Buffer
int32_t output_signal[N_SAMPLES];

// Function to simulate the FIR filter
void fir_filter(const int16_t *input, int32_t *output, size_t num_samples) {
    size_t i, j;
    int32_t accumulator;

    // Loop through each output sample
    for (i = 0; i < num_samples; i++) {
        accumulator = 0;
        
        // Loop through each tap for the convolution operation (Multiply-Accumulate)
        for (j = 0; j < N_TAPS; j++) {
            // Check boundary to prevent accessing memory before the start of the input array
            if (i >= j) {
                // Core DSP operation: Multiply and Accumulate (MAC)
                // We access the input signal with a delay of (i - j)
                accumulator += (int32_t)taps[j] * input[i - j];
            }
        }
        output[i] = accumulator;
    }
}

// Function to initialize input data
void initialize_input() {
    for (int i = 0; i < N_SAMPLES; i++) {
        // Use a simple pattern for deterministic simulation results
        input_signal[i] = (i % 100); 
    }
}

int main() {
    uint64_t start_cycles, end_cycles;
    uint64_t start_inst, end_inst;

    initialize_input();

    // 1. --- START PERFORMANCE MEASUREMENT ---
    
    // Use the symbolic CSR names 'mcycle' and 'minstret'
    // These names are recognized directly by the RISC-V GNU Assembler.
    
    // Clear the counters (set to 0)
    write_csr(mcycle, 0);
    write_csr(minstret, 0);
    
    // Read the *current* zero values to start measurement
    start_cycles = read_csr(mcycle);
    start_inst = read_csr(minstret);

    // 2. --- CORE DSP WORKLOAD ---
    fir_filter(input_signal, output_signal, N_SAMPLES);
    // ----------------------------

    // 3. --- END PERFORMANCE MEASUREMENT ---
    end_cycles = read_csr(mcycle);
    end_inst = read_csr(minstret);

    // Calculate elapsed time and instruction count
    uint64_t total_cycles = end_cycles - start_cycles;
    uint64_t total_inst = end_inst - start_inst;
    
    // Calculate CPI. Avoid division by zero in case of optimization issues, 
    // although for this workload, total_inst > 0 is guaranteed.
    double cpi = (total_inst > 0) ? (double)total_cycles / total_inst : 0.0;

    // Output Results
    printf("--- Performance Metrics ---\n");
    printf("Total Cycles (mcycle): %lu\n", total_cycles);
    printf("Total Instructions (minstret): %lu\n", total_inst);
    printf("Calculated CPI: %f\n", cpi);
    printf("--- Simulation Complete ---\n");

    // Print sample output to confirm execution integrity
    printf("Sample Output (0): %d\n", output_signal[0]);
    printf("Sample Output (500): %d\n", output_signal[500]);
    
    // FORCE FLUSH: Ensure all buffered output is sent before exiting
    fflush(stdout);
    
    return 0;
}
