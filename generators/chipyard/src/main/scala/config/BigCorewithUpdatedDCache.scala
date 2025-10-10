package chipyard
import org.chipsalliance.cde.config._
import freechips.rocketchip.subsystem._ 
import freechips.rocketchip.rocket._ 
import freechips.rocketchip.tile._

class WithNBigCoresDCache( 
    n: Int, 
    location: HierarchicalLocation, 
    crossing: RocketCrossingParams, 
    ) extends Config((site, here, up) => { 
        case TilesLocated(`location`) => { 
            val prev = up(TilesLocated(`location`), site) 
            val idOffset = up(NumTiles) 
            val big = RocketTileParams( 
                core = RocketCoreParams(mulDiv = Some(MulDivParams(
                    mulUnroll = 8, 
                    mulEarlyOut = true, 
                    divEarlyOut = true))), 
                dcache = Some(DCacheParams( 
                    nSets = 32, 
                    nWays = 4, 
                    rowBits = site(SystemBusKey).beatBits, 
                    nMSHRs = 0, 
                    blockBytes = site(CacheBlockBytes))), 
                icache = Some(ICacheParams( 
                    rowBits = site(SystemBusKey).beatBits, 
                    blockBytes = site(CacheBlockBytes)))) 
            List.tabulate(n)(i => RocketTileAttachParams( 
                big.copy(tileId = i + idOffset), 
                crossing 
            )) ++ prev 
        } 
        case NumTiles => up(NumTiles) + n 
    }) { 
        def this(n: Int, location: HierarchicalLocation = InSubsystem) = 
        this(n, location, RocketCrossingParams( 
            master = HierarchicalElementMasterPortParams.locationDefault(location), 
            slave = HierarchicalElementSlavePortParams.locationDefault(location), 
            mmioBaseAddressPrefixWhere = location match { 
                case InSubsystem => CBUS 
                case InCluster(clusterId) => CCBUS(clusterId) 
                } 
            )) 
        }
class BigCorewithDCacheUpdateConfig extends Config( 
    new WithNBigCoresDCache(1) ++ 
    new chipyard.config.AbstractConfig) // Default Chipyard base config