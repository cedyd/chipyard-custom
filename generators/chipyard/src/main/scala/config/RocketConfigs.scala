package chipyard

import org.chipsalliance.cde.config.{Config, Field} // Import Field for parameter keys
import freechips.rocketchip.prci.{AsynchronousCrossing}
import freechips.rocketchip.subsystem.{InCluster, WithInclusiveCache, InclusiveCacheKey} // FIX: InclusiveCacheKey moved here
import freechips.rocketchip.rocket.{WithL1DCacheWays, WithL1ICacheWays, WithNHugeCores}
import barf.{MultiNextLinePrefetcherParams, SingleStridedPrefetcherParams, SingleAMPMPrefetcherParams, WithHellaCachePrefetcher, WithTLICachePrefetcher, WithTLDCachePrefetcher}
import sifive.blocks.inclusivecache.{CacheParameters} // CacheParameters remains here


// --------------
// Rocket Configs
// --------------

// --- Custom Trait to Set Stable L2 Parameters ---
// This trait overrides the parameter key used by the Inclusive Cache generator.
class WithDefaultInclusiveCacheParams extends Config((site, here, up) => {
  case InclusiveCacheKey => up(InclusiveCacheKey, site).copy(
    // Override only the essential geometric properties for a stable 512 KiB, 8-way L2
    ways = 8,
    sets = 1024  // 512 KiB = 8 ways * 1024 sets * 64 bytes
  )
})

class RocketConfig extends Config(
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++ 		// single rocket-core
  new chipyard.config.AbstractConfig)

// DOC include start: high_associativity_rocket
class HighAssociativityRocketConfig extends Config(
//   new chipyard.config.WithNPerfCounters(8) ++
  // 1. **L2 PARAMETER OVERRIDE:** Apply the stable L2 configuration defined above.
  // new WithDefaultInclusiveCacheParams ++
  
  // Set number of L2 cache banks to 4
  // new freechips.rocketchip.subsystem.WithNBanks(1) ++
  
  // **L1 Cache Associativity Modification (Experiment Variables)**
  // Set L1 Data Cache to 2-way set-associative (Testing low associativity)
  new freechips.rocketchip.rocket.WithL1DCacheWays(16) ++ 
  
  // Set L1 Instruction Cache to 1-way set-associative (Testing Direct-Mapped)
  new freechips.rocketchip.rocket.WithL1ICacheWays(8) ++ 
  
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++
  new chipyard.config.AbstractConfig)
// DOC include end: high_associativity_rocket

class DualRocketConfig extends Config(
  new freechips.rocketchip.rocket.WithNHugeCores(2) ++
  new chipyard.config.AbstractConfig)

class TinyRocketConfig extends Config(
  new chipyard.harness.WithDontTouchChipTopPorts(false) ++ 		// TODO FIX: Don't dontTouch the ports
  new testchipip.soc.WithNoScratchpads ++ 						// All memory is the Rocket TCMs
  new freechips.rocketchip.subsystem.WithIncoherentBusTopology ++ // use incoherent bus topology
  new freechips.rocketchip.subsystem.WithNBanks(0) ++ 			// remove L2$
  new freechips.rocketchip.subsystem.WithNoMemPort ++ 			// remove backing memory
  new freechips.rocketchip.rocket.With1TinyCore ++ 				// single tiny rocket-core
  new chipyard.config.AbstractConfig)

class QuadRocketConfig extends Config(
  new freechips.rocketchip.rocket.WithNHugeCores(4) ++ 		// quad-core (4 RocketTiles)
  new chipyard.config.AbstractConfig)

class Cloned64RocketConfig extends Config(
  new freechips.rocketchip.rocket.WithCloneRocketTiles(63, 0) ++ // copy tile0 63 more times
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++ 			// tile0 is a BigRocket
  new chipyard.config.AbstractConfig)

class RV32RocketConfig extends Config(
  new freechips.rocketchip.rocket.WithRV32 ++ 				// set RocketTiles to be 32-bit
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++
  new chipyard.config.AbstractConfig)

// DOC include start: l1scratchpadrocket
class ScratchpadOnlyRocketConfig extends Config(
  new chipyard.config.WithL2TLBs(0) ++
  new testchipip.soc.WithNoScratchpads ++ 						// remove subsystem scratchpads, confusingly named, does not remove the L1D$ scratchpads
  new freechips.rocketchip.subsystem.WithNBanks(0) ++
  new freechips.rocketchip.subsystem.WithNoMemPort ++ 			// remove offchip mem port
  new freechips.rocketchip.rocket.WithScratchpadsOnly ++ 		// use rocket l1 DCache scratchpad as base phys mem
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++
  new chipyard.config.AbstractConfig)
// DOC include end: l1scratchpadrocket

class MMIOScratchpadOnlyRocketConfig extends Config(
  new freechips.rocketchip.subsystem.WithDefaultMMIOPort ++ 	// add default external master port
  new freechips.rocketchip.subsystem.WithDefaultSlavePort ++ 	// add default external slave port
  new chipyard.config.WithL2TLBs(0) ++
  new testchipip.soc.WithNoScratchpads ++ 						// remove subsystem scratchpads, confusingly named, does not remove the L1D$ scratchpads
  new freechips.rocketchip.subsystem.WithNBanks(0) ++
  new freechips.rocketchip.subsystem.WithNoMemPort ++ 			// remove offchip mem port
  new freechips.rocketchip.rocket.WithScratchpadsOnly ++ 		// use rocket l1 DCache scratchpad as base phys mem
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++
  new chipyard.config.AbstractConfig)

class L1ScratchpadRocketConfig extends Config(
  new chipyard.config.WithRocketICacheScratchpad ++ 			// use rocket ICache scratchpad
  new chipyard.config.WithRocketDCacheScratchpad ++ 			// use rocket DCache scratchpad
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++
  new chipyard.config.AbstractConfig)

class MulticlockRocketConfig extends Config(
  new freechips.rocketchip.rocket.WithAsynchronousCDCs(8, 3) ++ // Add async crossings between RocketTile and uncore
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++
  // Frequency specifications
  new chipyard.config.WithTileFrequency(1000.0) ++ 			// Matches the maximum frequency of U540
  new chipyard.clocking.WithClockGroupsCombinedByName(("uncore" 	, Seq("sbus", "cbus", "implicit", "clock_tap"), Nil),
  													("periphery", Seq("pbus", "fbus"), Nil)) ++
  new chipyard.config.WithSystemBusFrequency(500.0) ++ 		// Matches the maximum frequency of U540
  new chipyard.config.WithMemoryBusFrequency(500.0) ++ 		// Matches the maximum frequency of U540
  new chipyard.config.WithPeripheryBusFrequency(500.0) ++ 	// Matches the maximum frequency of U540
  // 	Crossing specifications
  new chipyard.config.WithFbusToSbusCrossingType(AsynchronousCrossing()) ++ // Add Async crossing between FBUS and SBUS
  new chipyard.config.WithCbusToPbusCrossingType(AsynchronousCrossing()) ++ // Add Async crossing between PBUS and CBUS
  new chipyard.config.WithSbusToMbusCrossingType(AsynchronousCrossing()) ++ // Add Async crossings between backside of L2 and MBUS
  new chipyard.config.AbstractConfig)

class CustomIOChipTopRocketConfig extends Config(
  new chipyard.example.WithBrokenOutUARTIO ++
  new chipyard.example.WithCustomChipTop ++
  new chipyard.example.WithCustomIOCells ++
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++ 		// single rocket-core
  new chipyard.config.AbstractConfig)

class PrefetchingRocketConfig extends Config(
  new barf.WithHellaCachePrefetcher(Seq(0), barf.SingleStridedPrefetcherParams()) ++ 	// strided prefetcher, sits in front of the L1D$, monitors core requests to prefetching into the L1D$
  new barf.WithTLICachePrefetcher(barf.MultiNextLinePrefetcherParams()) ++ 			// next-line prefetcher, sits between L1I$ and L2, monitors L1I$ misses to prefetch into L2
  new barf.WithTLDCachePrefetcher(barf.SingleAMPMPrefetcherParams()) ++ 				// AMPM prefetcher, sits between L1D$ and L2
  new freechips.rocketchip.rocket.WithNHugeCores(1) ++
  new chipyard.config.AbstractConfig)
