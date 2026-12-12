# Add yespower-smt algorithm (SmartieCoin) -- `yespower-smt` (1.1.50)

* New algorithm `yespower-smt` (aliases `smt`/`smartiecoin`): SmartieCoin's PoW, yespower 1.0, N=256, r=8,
  no personalization -- a "cache-tuned" variant confirmed directly from the coin's own
  `src/crypto/yespower/yespower.c` (`smartiecoin_yespower_v050`, active on mainnet since 2026-09-27),
  reusing the existing generic yespower core already shared with `yespowertide`/`yespower-advc`/
  `yespower-r16` -- no new C++ hash port needed, just a new named profile (smallest memory footprint of
  this family so far, 256 KB vs. 2-8 MB for the others). Self-test vector pulled from a real mainnet block
  past the fork-activation height, verified to beat the block's own recorded target before being trusted.
  SmartieCoin is a Bitcoin Core + Dash-style masternode fork: mining pays only the miner's share of the
  subsidy (18%, confirmed from the coin's own `GetMasternodePayment()`), the masternode's 72% and the
  periodic 10% treasury superblock are the pool's own concern, not this miner's. Plain Bitcoin-stratum wire
  protocol, standard 80-byte header. Verified end-to-end against the live smt-nodejs-pool
  (smt.pool-pay.com, TLS port): a real miner connected, received a real `yespower-smt` job, and had real
  shares accepted by the pool (7/0).

# Add Odocrypt algorithm (DigiByte) -- `odocrypt` (1.1.49)

* New algorithm `odocrypt` (aliases `dgb`/`digibyte`/`odo`): DigiByte's 5th MultiAlgo PoW. A 1:1 port of
  DigiByte-Core's own `OdoCrypt` (seeded SPN block cipher, 84 rounds, 640-bit block) + `Keccak-p[800,12]`
  pipeline, verified bit-exact against all 6 of the coin's own official `OdoCrypt::Encrypt` test vectors.
  The epoch key (DigiByte's "self-modifies every 10 days" schedule) is derived directly from the block
  header's own `nTime` field already present in every job -- no out-of-band seed needed from the pool,
  unlike RandomX's `seed_hash`. The constructed cipher schedule is cached per worker thread, keyed on the
  epoch key, rather than rebuilt on every single hash. Plain Bitcoin-stratum wire protocol, standard
  80-byte header, nonce at the usual offset 76. CPU-only, no memory-hardness (small fixed state, fits
  entirely in L1) -- a fast algorithm, comparable to other small-state ciphers, not RandomX-class.
  Verified end-to-end against the live dgb-nodejs-pool (dgb.pool-pay.com): a real miner connected,
  received an odocrypt job, and had thousands of real shares accepted by the pool.

# Qubic: fix duplicate/stuck solutions caused by a weak per-thread RNG seed (1.1.48)

* `src/qubic/Dispatch.cpp`'s worker threads each seeded their own `std::mt19937_64` from
  `std::random_device{}()` alone, with no per-thread salt. On this project's Windows cross-compile
  toolchain (old mingw-w64, gcc 8.3.0), that source can be weak/low-resolution enough that threads
  started microseconds apart get identical or correlated seeds -- confirmed from a real user's log:
  one accepted solution followed by 18 straight "duplicate solution" pool rejects (other threads
  independently computing and submitting the exact same nonce), then the same score repeatedly
  reappearing as a discarded stale attempt across several job rotations, which a real RNG collision
  that rare cannot explain. Fixed by mixing the thread index, a high-resolution timestamp, and a hash
  of the thread's own `std::thread::id` into each thread's seed via `std::seed_seq`, guaranteeing a
  distinct seed per thread even if `random_device` itself returns the same value to all of them.

# Qubic: fix a qualifying score being silently discarded without a submit (1.1.47)

* `src/qubic/Dispatch.cpp`'s worker loop recorded a found score into the displayed "best score this
  round" stat BEFORE checking whether the job had rotated mid-attempt -- so a stale-but-qualifying
  attempt (score <= threshold) would show up in the log as an apparent win, while the very next line
  silently dropped it without ever queuing a submit. Fixed by moving the staleness check before the
  score is recorded, and added an explicit log line for this specific case (a qualifying score
  discarded because its job rotated) so it's visible instead of silent if it happens again.

# Add Vexta (VTX) mining support: new `rx/vtx` algorithm (1.1.46)

* Vexta's RandomX is stock (confirmed: its own `depends/packages/randomx.mk` pulls
  `tevador/RandomX` tag v1.2.3 directly, no fork; no custom flags/salt/personalization in its own
  wrapper) -- the only coin-specific part is a seed-height schedule (epoch 2048, lag 64,
  floor-based) that differs from Monero's, and that is the POOL's job (it computes and sends
  `seed_hash` per job), not the miner's. So this needed no new hashing code at all: just a new
  algorithm id and the right `nonceOffset` (76, a plain 80-byte Bitcoin-style header, no commitment
  field unlike `rx/pp`/`rx/scash`).
* Real end-to-end test passed against the real vtx-nodejs-pool: connected, received real jobs (the
  seed matched independently on both sides), submitted shares, accepted.
* `-a rx/vtx` or `--coin=vtx`; login is your Vexta address, optionally with a worker name. The
  package has it as `config-vtx.json`.

# Add Cascoin (CAS) mining support: new `minotaurx` algorithm (1.1.45)

* Cascoin's CPU-only PoW ("MinotaurX" -- the coin also has a separate SHA256 ASIC side this miner
  deliberately does not support): SHA512 seed over the 80-byte header, a fixed 22-node binary
  hash-selection tree ("Torture Garden", hand-wired, not derived from any runtime data), 16
  candidate SPH primitives chosen once from the seed's own bytes, traversal branches left/right by
  the last byte of each node's output, 7 nodes per path. The final gate node is always forced to a
  yespower pass (N=2048, r=8, its own salt) rather than modulo-selected -- the "X" hardening,
  confirmed to be the only variant Cascoin's own consensus code ever uses for real blocks.
* 15 of 16 primitives are linked from the existing `ghostrider` library (no re-vendoring); SHA-512
  (which `ghostrider`'s own `sph_sha2.c` doesn't implement, only 224/256) comes from OpenSSL
  directly, already linked for TLS. yespower core reused from the existing `yespower` library.
* Self-test is a real mainnet Cascoin block (height 362001), independently confirmed via a separate
  implementation (the pool's own test suite) to be a real MinotaurX block whose hash beats its own
  recorded difficulty target. Real end-to-end test passed against the real cas-nodejs-pool:
  connected, received real jobs, submitted shares, all accepted.
* `-a minotaurx` or `--coin=cas`; login is your Cascoin address, optionally with a worker name. The
  package has it as `config-cas.json`.

# Add FortuneBlock (FTB) mining support: new `fortunehash` algorithm (1.1.44)

* FortuneBlock's own PoW hash is a GhostRider-shaped algorithm but genuinely different, not an
  alias: 11 core SPH hash functions in 5/5/1 segments over 14 rounds (GhostRider uses 15 functions
  in uniform 5/5/5 segments over 18 rounds), confirmed by diffing FortuneBlock's own `hash.h`/
  `hash_selection.h` against Raptoreum's real upstream source. The same 6 CryptoNight sub-hash
  variants as GhostRider are reused as-is (confirmed byte-identical), as are the already-vendored
  sphlib core-hash primitives from `src/crypto/ghostrider` -- `fortunehash` links against that
  existing static library for those symbols instead of re-vendoring them, so there is no
  duplicate-symbol risk between the two algorithm libraries.
* Self-test is a real historical FortuneBlock mainnet block (height 100000), not a synthetic
  vector: its expected hash was computed independently by linking a standalone test program
  directly against FortuneBlock's own compiled consensus objects (not this ported code), and
  confirmed to beat that block's own recorded difficulty target.
* `-a fortunehash` or `--coin=ftb`; login is your FortuneBlock address (`F...`), optionally with a
  worker name. The package has it as `config-ftb.json`.

# Qubic (QUBIC): shows the real best score reached each round (1.1.43)

* The console now also prints the real best (lowest) score seen across all threads every ~60s,
  right next to the job's own threshold -- so it's visible how close real attempts are actually
  getting, instead of only knowing a solution hasn't been found yet with no further detail.

# Qubic (QUBIC): reports a real attempts/hour rate (1.1.42)

* Qubic mining now prints its own real attempts/hour rate to the console every ~60s, and reports it to
  the pool (`EVENT_REPORT_HASHRATE`, already in the protocol client but never actually called until
  now) -- the pool's `/workers` API always showed `hashrate: 0` before this, not because mining was
  idle, just because nothing ever sent a real number.

# Qubic (QUBIC): fixes a silent crash on CPUs older than ~2013 (1.1.41)

* **Fixes a real bug: `-a qubic` crashed instantly with no error message at all on CPUs from before
  roughly 2013** (confirmed on an Intel Xeon E5-2650, Sandy Bridge, 2012). Qubic's vendored FourQ curve
  code genuinely needs the ADX/BMI2/RDRAND instruction sets, but the build was applying those compiler
  flags to the WHOLE of `Dispatch.cpp`/`keyUtils.cpp` -- including the mining/networking code that
  doesn't use them at all -- letting the compiler opportunistically use those instructions anywhere in
  those files. Direct-address Qubic mining (the only mode this miner supports) never actually needs the
  FourQ code (`getPublicKeyFromIdentity` is a plain decode, not curve math), so this was pure
  collateral damage from over-broad compile flags, not anything inherent to mining itself.
* Split the FourQ curve arithmetic into its own file/translation unit (`keyUtilsEcc.cpp`), so only it
  gets the special compiler flags; everything else, including the whole mining hot path, now builds
  and runs on any 64-bit CPU again, same as before Qubic was added.
* Also replaced a hardware-RDRAND call in the Qatum network code (a plain session-correlation id, not
  a secret) with a portable PRNG, for the same reason.

# Qubic (QUBIC): real scoring algorithm upgrade, fixes every solution verifying false (1.1.40)

* **Fixes a real bug: every submitted solution that got through the (now-fixed) 1.1.39 format check
  still verified false against the live network.** `score_bpp9000.h`'s whole scoring engine was still
  the pre-EP240 algorithm (population=64, windowWidth=672, no shift mechanic) -- the pool's own native
  addon was upgraded to the current post-EP240 algorithm (population=1024, windowWidth=8760,
  sequenceLength=8928, a rolling-shift-window + advanceThreshold mechanic) once already, this miner's
  own copy never was. Wiring/initial-neuron-values are now root-material-derived (matching the real
  network), not read from the task file's topology block.
* Rewrote the scorer as a direct port of qubic/core's current production reference, cross-checked
  bit-exact against the pool's own real native addon on two independent real inputs (identical scores
  both times: 5833/5833 and 5965/5965) -- not a self-consistency check, a real side-by-side comparison
  against the network's own authoritative implementation.
* `Dispatch.cpp`'s call to `computeScoreFromParent` now passes the full parent ANN (initial values +
  wiring + LUT), not just the LUT -- the old call only ever inherited the LUT, silently dropping the
  other two fields a real child must inherit from its parent.

# Qubic (QUBIC): fixed EVERY submission being rejected (1.1.39)

* **Fixes a real, 100%-reproducible bug: every single solution submission was rejected by the pool
  with "invalid submit packet (canonical ant nonce required)".** The real network's canonical ant
  nonce encoding grew a "mode" field (bits 4-5 of `nonce[1]`, must be `WIRING`) since this vendored
  scorer was first pulled in -- the pool's own native addon was updated for this once already (see
  the earlier `critical-qatum-addon-old-algorithm-version` fix), but poolpayminer's own copy of
  `score_bpp9000.h` and its nonce generator were never carried over to the new encoding, so every
  nonce this miner ever produced was built in the OLD format and rejected outright. Found live from a
  real user's miner: it mined correctly, found real candidate solutions, and every one bounced.
* Fixed `lutEntriesPerStep()`/`isCanonicalAntNonce()` in `score_bpp9000.h` and the nonce generator in
  `Dispatch.cpp` to match the real network's current encoding exactly -- cross-checked directly
  against the pool's own real validator function (`qatum-protocol-src/src/utils/bpp9000.ts`): the new
  encoding passes, the old one now correctly fails the same check. The actual score math is
  unaffected (L/K are the same values either way, only how they're packed into the nonce byte changed).

# Qubic (QUBIC): real TLS support, `--tls` (1.1.38)

* **Adds real TLS to the Qubic/Qatum connection** (`--tls`, or `"tls": true` in a pool config entry)
  -- until now this was the one algorithm with no TLS option at all, a plain, unencrypted TCP socket
  only. Some networks' DPI kills a long-lived connection that doesn't look like TLS traffic (confirmed
  on a real user's own home network, mining Qubic specifically) -- `-a qubic -o
  qubic.pool-pay.com:3011 -u <identity> -p x --tls` connects over a real TLS 1.3 session instead,
  verified end to end on both Linux and Windows against the pool's own new TLS listener (real
  handshake, subscribe, job, correct threshold, live task-data fetch all confirmed working).
* The pool side (`qubic.pool-pay.com:3011`) now runs the exact same Qatum handler over `tls.createServer`
  alongside the existing plain port 3001 -- nothing changes for anyone already connecting without
  `--tls`, port 3001 keeps working exactly as before.

# Qubic (QUBIC, bpp9000 useful proof of work) support (1.1.37)

* **New algorithm `qubic`** (`-a qubic`): Qubic's "useful proof of work" (bpp9000 ant-colony), a
  fundamentally different model from every other algorithm here -- instead of hashing, the miner
  searches for solutions that improve a real neural network, verified against a vendored copy of the
  official Qiner reference miner's own scorer. Speaks the real, currently-accepted Qatum protocol
  (plain TCP, newline-delimited JSON) directly against pool-pay.com's own Qubic pool. Self-contained
  side path (`src/qubic/Dispatch.{h,cpp}`, same pattern as Riecoin's own dispatcher) -- one attempt
  costs real CPU seconds-to-minutes, not hashes/second, so it can't fit the normal Algorithm/Job/Pool
  abstraction. Needs a reasonably modern CPU (ADX/BMI2/RDRAND, Haswell/Excavator-era or newer, 2013+)
  for the vendored FourQ/K12 crypto this algorithm's identity/signing math needs -- scoped to just
  this algorithm's own files so every other algorithm keeps working on older CPUs.
* Fixed a real bug found via a live end-to-end test against pool-pay.com's own Qubic pool: the client
  never read the `threshold` field the pool's own job packet carries, so the submit check
  (`score <= threshold`) was silently comparing against 0 (an unreachable "perfect" score) on every
  job after the first -- meaning no real miner could ever have submitted an accepted solution, even
  though everything else (connecting, scoring, job handling) worked correctly.
* Windows cross-compile support for `qubic`: the vendored crypto/network headers assumed Windows meant
  real MSVC (`_MSC_VER`), which mingw (the actual toolchain this project's Windows builds use) never
  defines even though it does target Windows -- fixed the platform checks, a resulting symbol
  collision between this algorithm's own software fallbacks and mingw's own `<winnt.h>` declarations
  of the same names, and a couple of smaller mingw-vs-MSVC API differences (`inet_ntop`'s constness,
  `_WIN32_WINNT` gating, `sscanf_s` not existing under mingw).
* Verified end to end on both platforms against the real, live pool: subscribes, receives a real job
  with the correct threshold, after the fixes above (confirmed via a real Linux test and, separately,
  the real Windows binary run under `wine64`).
* **Fixed a real correctness gap found while re-auditing this same release before its first public
  announcement: the bundled `bpp9000-mainnet.task` snapshot goes stale within about an hour (its
  `dataHash` rotates hourly with the network's own BTC price feed), and the real Qatum pool protocol
  has no way to hand a client fresh task bytes at all -- it only ever sends `topologyHash`/`dataHash`,
  never the data itself. A client with no live-fetch path would silently score against a dead task
  forever, with zero error message telling the user why nothing is ever accepted.** Fixed with a real
  live-fetch: `qubic` now talks directly to a real Qubic node every 45 minutes (the same binary peer
  protocol, `REQUEST_BPP9000_TASK_DATA`, that `qatum-protocol-src`'s own offline tooling already used)
  and swaps in the fresh task data automatically -- worker threads reload transparently, no restart
  needed. Verified against two independent real nodes agreeing on the identical freshly-fetched hash,
  and a full round trip through the real production scorer loading the freshly written file back.
  This is why this release was held back after its first build -- the earlier binary had the bug
  above and was pulled before anyone downloaded it.

# Per-pool nonce offset for cn/upx2 (uPlexa) + AdventureCoin (ADVC, yespower-advc) (1.1.36)

* **Fixed `cn/upx2` mining against uPlexa (UPX)**: 1.1.35's WrkzCoin fix hardcoded a blanket byte-73
  nonce offset for the whole `cn/upx2` algorithm family, which is correct ONLY for WrkzCoin's own
  non-standard, nested "parent block" merge-mining-placeholder block layout -- uPlexa shares the same
  `Algorithm::CN_UPX2` enum value but uses the plain standard byte-39 offset every other CryptoNote fork
  uses. Replaced the blanket per-algorithm branch with a genuine per-pool flag: `Job::setNonceOffsetOverride()`
  lets a pool say where its own nonce lives via an optional `"nonce_offset"` stratum field
  (`Client::parseJob`), applied before `Job::setBlob()` runs. WrkzCoin's own pool (`wrkz-nodejs-pool`)
  now sends `nonce_offset: 73` in every job; uPlexa's pool sends nothing and correctly falls through to
  the ordinary byte-39 default -- zero behavior change for WRKZ or for every other coin/algorithm.
  **uPlexa's own public pool (`upx.pool-pay.com`) just went live with an open stratum -- this release
  fixes a real, live bug: anyone pointing the previous v1.1.35 binary at it would have had every single
  share rejected.**
* Verified end to end against both real pools: uPlexa shares genuinely accepted (16/0) against the real
  uplexa pool; WrkzCoin shares still genuinely accepted (37/0) against the real, restarted wrkz-pool
  after this refactor.
* **New algorithm `yespower-advc`** (aliases `advc`, `adventurecoin`): AdventureCoin (ADVC) proof of work,
  yespower 1.0, N=2048, r=32, personalization `Let the quest begin` (19 bytes), 8 MB per thread --
  confirmed from the node's own `CBlockHeader::GetPoWHash()` (`src/primitives/block.cpp`), NOT the
  coin's own dead `yespower.c` wrapper (never called by consensus) that an earlier research pass wrongly
  matched to `yespower-r16`. Self-test vector is the real mainnet genesis block header, independently
  verified to beat its own recorded difficulty target. ADVC's own pool is not public yet (still syncing
  its node), so this is self-test-verified only, not yet tested against a real live pool.

# WrkzCoin (WRKZ) nonce offset fix for cn/upx2 (1.1.35)

* **Fixed `cn/upx2` mining against WrkzCoin (WRKZ)**: `Job::nonceOffset()` only had the generic
  CryptoNight-family default (byte 39), which is wrong for this specific coin -- WrkzCoin's real
  block-template blob is not the simple "header+nonce" shape most CryptoNote forks use; the real PoW
  nonce lives at byte offset 73, inside a nested "parent block" merge-mining-placeholder sub-header
  (confirmed empirically against the real live daemon, see the `wrkz-nodejs-pool` repo's own
  `blobtool.js`). Added a `cn/upx2`-specific case, same pattern as the existing RX_SCASH/RX_PP/
  VERUSHASH/X16RS special cases right next to it. Without this every real WRKZ share was rejected as
  "Bad hash" (the miner and the pool were correctly hashing different bytes, for different nonce
  positions). No new algorithm was needed -- `cn/upx2` already existed in this project (shared with
  Uplexa); this was purely a per-coin nonce-position fix.
* Verified against the real, live `wrkz.pool-pay.com` pool: real shares genuinely accepted end to end
  (16/0, then again 14/0 after a later config change, zero rejected either time).
* **Caveat for later, if a different coin is ever wired up on this same `cn/upx2` algorithm with the
  STANDARD 39-byte layout** (e.g. Uplexa itself): this blanket per-algorithm branch would need to become
  a per-pool flag instead -- noted in the code comment.

# The algorithm rx/pp for PoolPayCoin (1.1.34)

* **New algorithm `rx/pp`** (`Algorithm::RX_PP`, alias `randomx/pp`, `randompp`): PoolPayCoin (PPC) proof of work, RandomX 1.2.1 with the Argon2 salt
  `RandomX-PoolPay\x01` and the commitment: the value compared with the target is `randomx_calculate_commitment(header, hash)`, the hash itself goes into the block header.
  Same construction as `rx/scash` (own salt only, everything else -- the 112 byte header, nonce at offset 76, `Tweak_V2_COMMITMENT` -- identical). Configuration:
  `RandomX_ConfigurationPP`. PoolPayCoin is a brand-new chain (own genesis block, not a fork of an existing live network); verified against the real `poolpaycoind`
  and `ppc-nodejs-pool`: real shares accepted end to end (vardiff retargeted 5000 -> 10000 after real accepted shares arrived faster than the target rate).
* `packaging/ppc/config.json`: ready config for ppc.pool-pay.com.

# Add CryptoNight-GPU algorithm support (Conceal / CCX) (1.1.33)

* **New algorithm `cn/gpu`** for Conceal (CCX): the coin's real proof-of-work since its block_major_version 8
  hard fork (LWMA1, CN-GPU, Halving) is CryptoNight-GPU, not the old `CRYPTONIGHT_CONCEAL`/`cn/ccx` variant --
  the local reference source used to validate that old variant turned out to be 6 years stale. Vendored the
  real algorithm (Ryo Currency Project's `cn_pow_hash_v3`) verbatim from current upstream, wrapped in its own
  namespace with renamed C symbols to avoid colliding with other vendored crypto in this codebase. Verified
  byte-identical against a pristine build of the same upstream files for 3 test vectors (now the self-test).
* **Fixed the same missing-thread-profile bug class as 1.1.31 (VerusHash)/1.1.32 (Kryptokrona) for `cn/gpu`
  before it ever shipped**: `CpuConfig::generate()` had no `CN_GPU_FAM` specialization, so any run without an
  explicit `--threads` override (i.e. every normal/`--auto` user) would have gotten an empty thread profile
  and the client would have decided the algorithm was "disabled", closing the connection right after the
  first job. Fixed with the same `generate<Algorithm::CN_GPU_FAM>` specialization every other single-algorithm
  family already has.
* **Fixed a real Windows cross-compile blocker**: the vendored `cn_slow_hash.hpp` depended on
  `boost/align/aligned_alloc.hpp`, which isn't reachable under the mingw-w64 cross-compile sysroot used for
  Windows builds. Replaced with a small portable wrapper (`posix_memalign` on Linux, `__mingw_aligned_malloc`
  on Windows -- not `_aligned_malloc`, which MinGW's own `malloc.h` only declares when no SSE/AVX intrinsics
  header has been included first in the same translation unit, a condition this file's own includes can't
  guarantee).
* Real end-to-end tested against a live, fully-synced Conceal mainnet node and its own real pool on both
  Linux and Windows (the latter under `wine64`, cross-compiled): real shares accepted with no `--threads`
  override. Open at conceal.pool-pay.com (stratum currently restricted to the pool operator while the rest
  of the launch checklist is completed).

# Add Kryptokrona (XKR) algorithm support (1.1.32)

* **New algorithm `kryptokrona`** for Kryptokrona (XKR): the coin's own real `cn_turtle_lite_slow_hash_v2`,
  vendored verbatim from the node's own source and wired in as a standalone algorithm (own CpuConfig_gen.h
  auto-thread-profile specialization from day one, same class of fix as 1.1.31's VerusHash bug). This is
  **not** the same algorithm as this project's existing `cn-pico`/`cryptonight-turtle` -- cross-checked
  against the real node's own compiled code and confirmed they produce different hashes for the same
  input despite matching memory/iteration parameters, so it needed a real, separate vendor port rather
  than reusing the existing one. Plain cryptonote-nodejs-pool blob+target stratum (no new wire-protocol
  code needed, unlike VerusHash/RandomY). Real end-to-end tested against a live, fully-synced XKR mainnet
  node and its own real pool: real shares accepted with no `--threads` override on both Linux and Windows.
  Open at xkrona.pool-pay.com.

# Fix VerusHash never getting an auto-generated CPU thread profile (1.1.31)

* **`-a verushash` without an explicit `--threads` override never actually mined.** `CpuConfig::generate()`
  builds a default CPU thread profile per algorithm family on first use, but the `VERUS` family was missing
  from its hardcoded list (every other single-algorithm family -- GhostRider, X16RS, Yespower, ... -- was
  there). Any run without `--threads` -- which is every normal user, and in particular every `--auto` user --
  got an empty thread profile, so the miner itself decided verushash was disabled and closed the connection
  right after the very first job ("incompatible/disabled algorithm \"verushash\" detected, reconnect"), looping
  forever. Confirmed on real `--auto` traffic against the live pool: logins succeeded, then disconnected
  immediately, every ~6 seconds. Fixed with the same one-line `generate<Algorithm::VERUS>` specialization every
  other algorithm family already has. Verified end-to-end against the real, live pool on both Linux and Windows
  (under Wine) with no `--threads` override: auto-generates a real `verushash` thread profile, connects, and
  gets shares accepted immediately.
* **Windows build, unrelated housekeeping:** fixed three source files (`Chrono.cpp`, `Taskbar.cpp`,
  `BasicCpuInfo_arm_win.cpp`) that included Windows SDK headers using Windows' own case-insensitive spelling
  (`Windows.h`, `Shobjidl.h`, `Objbase.h`); this only ever worked by luck on a case-sensitive Linux build host
  (stale cached object files), and broke the moment a genuinely clean rebuild was attempted. Fixed to the real,
  lowercase MinGW filenames.

# Fix the Windows build's missing TLS support; fix a real stack buffer overflow in verusHash() (1.1.30)

* **Windows TLS was silently OFF on every past Windows build.** `cmake/OpenSSL.cmake`'s `find_package(OpenSSL)`
  never located the already-built MinGW OpenSSL static libs (`poolpayminer-deps/win64/lib/{libcrypto,libssl}.a`,
  built successfully by `build-openssl-win.sh` long ago) when cross-compiling, so `WITH_TLS` fell back to `OFF`
  -- which also meant the build fell back to the `xmrig-notls` target, which then failed to link anyway because
  `EthStratumClient.cpp`'s SHA3-256 (`Keccak256Writer`, used by KCN/LCN's txhash rule) calls OpenSSL's `EVP_*`
  functions unconditionally, not gated behind `WITH_TLS` at all -- so the Windows build had TWO independent
  reasons to fail, previously misdiagnosed together as "missing MinGW OpenSSL dev headers." Fixed by passing
  `OPENSSL_ROOT_DIR`/`OPENSSL_INCLUDE_DIR`/`OPENSSL_CRYPTO_LIBRARY`/`OPENSSL_SSL_LIBRARY` explicitly to `cmake`
  for the Windows toolchain file (the libraries were always there, `find_package` just couldn't see them cross-
  compiling without the hint). Verified for real: a real session, under `wine64`, against the real, live
  `vrsc.pool-pay.com:5151` pool shows `TLSv1.3` negotiated and real shares accepted.
* Fixed a real stack buffer overflow in `CpuWorker.cpp::verusHash()`: it hardcoded a fixed 1344-byte solution
  buffer and a fixed 3-byte compactsize prefix, with a comment wrongly asserting "VerusHash2.2's solution size
  never varies" -- a real historical VRSC mainnet block was found with a 2912-byte solution (solution length
  depends on how many PBaaS sub-headers it carries, not a fixed algorithm property). Now sized/prefixed
  generically from the job's own solution length, matching `blockBuilder.js`'s own `varint()` encoding on the
  pool side.
* Investigated (and ruled out) a suspected deeper VerusHash correctness bug: comparing the pool's hash
  computation against an already-mined historical block looked like a mismatch, but turned out to be an invalid
  comparison -- that block was found via VerusCoin's OTHER valid proof-of-work method (varying bytes inside the
  solution's tail, not the header's nonce field), which this pool/miner never uses. Confirmed empirically
  (built a tool that links directly against the real node's own compiled code) that for a candidate matching
  THIS pool's actual method, the miner's hash and the real node's hash agree exactly. No change was needed to
  the hash computation itself -- see `vrsc-project.md`/`critical-vrsc-hash-pbaas-mismatch.md` for the full story.

# Enable `verushash` (VerusCoin / VRSC) by default; fix a real submit-nonce byte-order bug (1.1.29)

* `-a verushash`'s wire protocol/hash-call integration was built and verified end-to-end against a fake
  local pool in an earlier session (see vrsc-project.md), but never against the real, fully-synced VRSC
  mainnet node until now. A real end-to-end test against the real `vrsc-nodejs-pool` turned up one real
  bug: `EthStratumClient.cpp`'s VERUSHASH `submit()` formatted the found nonce as big-endian hex TEXT of
  the integer (`std::hex << result.nonce`), but the header's own nonce field (written by the generic
  `WorkerJob` nonce-splicing machinery, same as every other algorithm here) stores it as the raw NATIVE
  (little-endian on x86) bytes of that same `uint32_t` -- e.g. value `0x12345678` sits in the header as
  bytes `78 56 34 12`, but was being sent to the pool as the text `"12345678"`, which the pool's
  `Buffer.from(nonceHex, 'hex')` turns into the BYTE-REVERSED value `12 34 56 78` -- a nonce the miner
  never actually hashed with. Every single submitted share failed the pool's independent re-check
  ("Low difficulty share"), even though this miner's own self-test and internal target comparison were
  both already correct (the bug was purely in what got reported back, not in the hashing itself). Fixed
  to hex-encode the raw native bytes directly (`Cvt::toHex`), the same pattern every other
  Bitcoin-stratum-family coin here already uses for its own submitted nonce (`DaemonClient.cpp`/
  `SelfSelectClient.cpp`). Verified: a real mining session against the real pool now gets thousands of
  real shares ACCEPTED (zero rejections except two benign "Job not found" races at a template-refresh
  boundary), correct vardiff retargeting observed.
* `WITH_VERUSHASH` now defaults **ON for Linux/Windows x86_64** (previously OFF everywhere, needed an
  explicit `-DWITH_VERUSHASH=ON`), matching `WITH_XCB`'s own platform-gated pattern -- the vendored
  AES-NI/PCLMUL VerusHash2.2 source has no portable/ARM fallback, so the option stays OFF on any other
  platform so a plain `cmake ..` there isn't broken by `-maes -mpclmul` failing to compile. Confirmed a
  default (no-flags) `cmake ..` on this Linux x86_64 host now builds `verushash` support with no
  changes needed elsewhere.
* This was found and fixed on the MINER side, together with a matching set of real pool-side bugs (an
  off-by-one coinbase scriptSig length, a missing `vJoinSplit` vector, and -- the real architectural
  fix -- that this chain's own `getblocktemplate` never hands back a submission-ready block at all, see
  `vrsc-nodejs-pool`'s own CHANGES.md and `vrsc-project.md` for the full story).

# Fix `rx/xcb` (RandomY) real hashrate: cache-only mode only, now full/dataset mode (1.1.28)

* Real user report: a real miner measured **11.25 H/s single-thread on an i7-7700** for `rx/xcb` --
  absurdly low for a RandomX-family algorithm. Root cause: the 1.1.27 wrapper
  (`src/crypto/xcb_randomy/xcb_randomy.cpp`) only ever called the real upstream library's CACHE-ONLY
  ("light") RandomX API (`alloc_cache`/`init_cache`/`create_vm` with `RANDOMX_FLAG_DEFAULT`, no
  `RANDOMX_FLAG_FULL_MEM`, no JIT, no HARD_AES) -- it never allocated or initialized a DATASET, which is
  what gives RandomX-family algorithms their real, fast hashrate; cache-only mode recomputes large chunks
  of the dataset on the fly per hash, which is the whole reason it's 10-90x slower than full/fast mode.
* Confirmed the real upstream `github.com/core-coin/RandomY` C/C++ source (already vendored here, see
  1.1.27's Windows-build entry below) exposes the IDENTICAL dataset/FULL_MEM public API as stock
  tevador/RandomX (`randomx_alloc_dataset`/`dataset_item_count`/`init_dataset`/`get_dataset_memory`/
  `release_dataset`, `create_vm` accepting a dataset + `RANDOMX_FLAG_FULL_MEM`) -- and that every one of
  these symbols already survived the existing strong-symbol-only `objcopy --redefine-syms` rename on
  BOTH the Linux and Windows vendored libraries already deployed here (built from source on 2026-10-16),
  so **no library rebuild or re-rename was needed**, only extending `xcb_randomy_upstream.h`'s
  declarations and rewriting `xcb_randomy.cpp`'s VM-creation path.
* `xcb_randomy.cpp` now builds a process-wide, `std::call_once`-guarded dataset (~264 MiB --
  `RANDOMX_DATASET_BASE_SIZE` 256 MiB + `RANDOMX_DATASET_EXTRA_SIZE` 8 MiB, confirmed from RandomY's real
  `configuration.h`) alongside the existing fixed-key ("56789") cache, initialized ONCE using ALL
  available CPU threads in parallel (`std::thread::hardware_concurrency()`, same chunking convention as
  `src/crypto/rx/RxDataset.cpp`'s own `init_dataset_wrapper`/thread-splitting for every other RandomX coin
  here). Every per-thread VM is then created with `RANDOMX_FLAG_FULL_MEM` plus whatever
  `xcbrndy_randomx_get_flags()` recommends for the running CPU (HARD_AES, JIT, Argon2 AVX2/SSSE3) instead
  of the old hardcoded `RANDOMX_FLAG_DEFAULT`. **Default is now full/fast mode** -- light/cache-only mode
  is kept as a real, working fallback (`xcb_randomy::setFullMode(false)`, wired to this project's existing
  `"randomx":{"mode":"light"}` config convention via a new `Miner::setJob()` hook, reused rather than
  inventing a new per-coin config key), auto-selected if the ~264 MiB dataset allocation ever fails
  (e.g. genuinely low RAM).
* **Correctness verified explicitly, not assumed**: an isolated standalone test (plain `gcc`, the real
  vendored `.a`, no xmrig involved) proved light and full modes give BYTE-IDENTICAL output for TWO
  independent real test vectors (go-randomy's own documented vector, and the `key="56789"`/
  zero-header/`nonce=42` cross-check vector through the real SHA3-512 seed-prep step). `xcb_randomy::
  selfTest()` now ALSO builds a one-off full-mode VM on every real startup (not just this session's
  one-off check) and checks it against the same real test vector light mode already checks -- a startup
  self-test failure on either mode refuses to report success.
* **Real, measured before/after** (same i7-7700 measurement convention as the original 11.25 H/s number,
  real live pool, real accepted shares, not a synthetic benchmark): **single-thread light mode (now with
  JIT/HARD_AES auto-detected too, not just the dataset change) ~148 H/s; single-thread full/dataset mode
  ~1000 H/s (~89x the original 11.25 H/s); 4 threads full mode ~3580 H/s.** Dataset build itself (the one
  real one-time startup cost) took well under a second to ~5s multi-threaded on this CPU.
* **Real Windows-specific finding, caught by actually running the cross-compiled `xmrig.exe` under
  `wine64` against the live pool (not just checking that it links)**: with `RANDOMX_FLAG_JIT` enabled (the
  `get_flags()` baseline), the Windows build reliably page-faults on the very first VM creation under
  `wine64` -- reproduced in BOTH light and full mode, isolated to the JIT flag specifically by testing
  each flag combination individually, and confirmed fixed (zero crashes, real accepted shares against the
  live pool) by disabling only `RANDOMX_FLAG_JIT` on Windows. Root cause not chased further (plausibly an
  old wine-4.0 self-modifying-code/W^X quirk specific to this emulation layer, not necessarily a bug on
  real Windows -- this environment has no real Windows to verify that on) -- JIT stays OFF on the Windows
  build out of real, demonstrated caution; HARD_AES/Argon2 AVX2/SSSE3 are untouched (pure data-path flags,
  never implicated). The dataset/FULL_MEM speedup itself (the actual fix) is unaffected: Windows under
  `wine64` ran stably at ~32-33 H/s single-thread full mode with real shares accepted by the live pool
  (real native Windows, without wine's emulation tax and without this JIT caveat applying the same way,
  should do noticeably better than this wine-measured number, but that could not be verified here).
* **Pool-side hasher also upgraded** (`xcb-nodejs-pool/hasher/`, a separate, self-contained copy of the
  same wrapper + vendored library used for real-time share validation): found, while checking whether this
  mattered, that `lib/pool.js`'s `onSubmit()` calls the hasher for EVERY real submitted share (vardiff
  credit AND block-candidate checks), not just occasional candidates -- so it hashes at roughly the same
  real volume as a connected miner. Since this helper is a native Linux-only process (no Windows/wine
  build, so the JIT caveat above doesn't apply), it now always runs in full/dataset mode with JIT enabled,
  verified the same way (byte-identical self-test, real restart against the live, already-running
  `xcb-pool.service`, zero hasher-caused share rejections afterward). RAM cost: ~264 MiB extra per hasher
  process (`config.json`'s `hasher.threads`, 2 by default -- ~528 MiB total, confirmed via the real
  process RSS after restart).
* No new config keys invented: both sides reuse this project's existing `"randomx":{"mode":...}`
  convention (miner) or are simply always-on (pool-side hasher, a server-side process, not an end-user
  setting).

# Add Windows x64 build for `rx/xcb` (RandomY) (1.1.27, same version, Windows asset added)

* The 1.1.27 release above shipped Linux x86_64 only. This adds a real Windows x64 build of the same
  `rx/xcb` algorithm, without ever downloading a prebuilt Windows binary from go-randomy's own releases
  (an earlier attempt at that was correctly blocked by this environment's own safety classifier and was
  not re-attempted).
* Instead, both `librandomy_xcb.a` libraries (Linux and Windows) are now compiled by this project itself
  from the real, unmodified upstream RandomY C/C++ source tree (`github.com/core-coin/RandomY` -- the
  actual source go-randomy's own CI compiles into its prebuilt releases), using the system GCC for Linux
  and this project's existing mingw-w64 cross-compiler (`toolchain-mingw64.cmake`, the same toolchain
  every other coin's Windows build already uses here) for Windows. Building the real upstream source
  tree unmodified, rather than reconstructing RandomY's config inside this project's own differently-laid
  -out RandomX engine, turned out to reproduce the correct test vector on the first try on Linux -- the
  earlier mismatch documented above was specific to this project's own reimplementation, not to any
  missing/wrong documented config constant.
* Symbol rename (`objcopy --redefine-syms`, `randomx_*` -> `xcbrndy_*`) now excludes PE/COFF
  COMDAT-folded sections (`.text$<mangled-name>` etc. with the `LINK_ONCE_DISCARD` flag, found via
  `objdump -h`) on Windows, mirroring the existing ELF weak-symbol exclusion used on Linux -- both are
  the C++ ABI's vague-linkage mechanism (template instantiations, inline member functions,
  typeinfo/vtables) and must stay mergeable with this project's own identically-named RandomX engine
  symbols, or the result is an ODR violation.
* Verified on both platforms: the renamed library still reproduces the real go-randomy test vector
  (`key="test key 000"`, `input="This is a test"` -> `0e9ab13e...`). The Windows PE library was confirmed
  by actually executing it under `wine64` (installed for this verification), not just checking that it
  links; the full cross-compiled `xmrig.exe` (`-DWITH_XCB=ON`) passed its own internal self-test
  (`cpu READY`, not a self-test-failed error) and exchanged real `rx/xcb` stratum traffic with the live
  `xcb-nodejs-pool`, at 1 and 4 threads, under `wine64`.
* `WITH_XCB` now defaults ON on Windows x86_64 too (previously Linux x86_64 only).
* Windows asset (`poolpayminer-1.1.27-win64.zip`) added to the existing `v1.1.27` GitHub release (no new
  tag/release created); `SHA256SUMS-1.1.27.txt` updated to include it. All coin sites' `/downloads/` pages
  (the 21 sites whose win64 row was still on stale 1.1.26, plus a brand-new win64 row added to
  xcb.pool-pay.com, which never had one) updated to the new 1.1.27 Windows build.

# Add Core Blockchain (XCB): new `rx/xcb` algorithm, RandomY (1.1.27)

* New `Algorithm::RANDOMY` family and `rx/xcb` algorithm id (aliases `xcb`, `randomy`, `--coin=xcb`) for
  **Core Blockchain (XCB)**, an account-based, EVM-like chain (geth v2 fork) -- structurally different
  from every other coin here: the node builds the whole block itself (no coinbase/merkle tree at all)
  and hands out mining work over a classic geth/ethash-family `cryptore_getWork`/`submitWork` RPC, not a
  Bitcoin-style block template.
* RandomY is a tuned fork of Monero's RandomX (different Argon2 iteration count/salt, program size,
  scratchpad sizing vs. the reference/Monero configuration), with two coin-specific wrinkles: a fixed,
  never-rotated dataset key (`"56789"`, no per-epoch DAG logic needed) and a `SHA3-512(sealHash ||
  nonce)` seed-prep step fed into the hash in place of the raw header RandomX normally hashes. Vendors
  the real, prebuilt `librandomy` the upstream `go-core` node itself links (binary-renamed via `objcopy
  --redefine-syms` to avoid colliding with this project's own, differently-configured RandomX engine),
  not a reimplementation -- reconstructing RandomY's config inside this project's own RandomX engine was
  tried first and produced a wrong hash against the real library's own documented test vector, so that
  approach was abandoned in favor of vendoring the real library directly.
* `Pool.cpp`: added the `RANDOMY` family to the `EthStratumClient` selection whitelist. A dedicated
  `RX_XCB`-only branch (not the shared default ethash-style path) handles this coin's own invented wire
  shape: 5-field `mining.notify` (`job_id, sealHashHex, targetHex, heightHex, clean_jobs`), 3-field
  `mining.submit` (`worker, job_id, nonceHex`) -- no `mixHash` param at all, since RandomY has no
  DAG-mixing concept the way real ethash/KawPow do.
* `CMakeLists.txt`: new `WITH_XCB` option, **default ON on Linux x86_64** (the only platform the
  vendored static library is built for -- `src/crypto/xcb_randomy/CMakeLists.txt` fails loudly with a
  `FATAL_ERROR` on anything else rather than silently skipping), default OFF everywhere else so this
  change doesn't break a plain `cmake ..` on Windows/other targets. **Windows build not done this pass**
  -- the Windows build of the vendored static library itself is a known, explicitly deferred gap; `xcb`
  mining is Linux x86_64 only for now. (Addressed in the follow-up entry above this one, same version:
  Windows x64 now also supported.)
* Real end-to-end test against the live, fully-synced Core Blockchain mainnet node (via `xcb-nodejs-pool`,
  itself polling the real node over an SSH tunnel): real jobs at advancing block heights, real shares
  accepted at 1 and 2 threads, both over localhost and the public `xcb.pool-pay.com:6200` hostname.

# Fix Kylacoin (KCN) coinbase/merkle-root hashing: sha3d, matching the pool (1.1.26)

* Kylacoin's own `CTransaction::ComputeHash()` uses double SHA3-256 (`Hash3Writer`), unconditionally for every
  transaction, not Bitcoin's standard double-SHA256 -- confirmed directly in the node's own source. The miner's
  own independent coinbase/merkle-root reconstruction (used to check its own submitted shares) now does the
  same for `flex`'s `FLEX_KCN` id, reusing the same helper added for Lyncoin below (now generalized as
  `sha3d_flex_coinbase()`).
* This is the matching client-side half of a pool-side fix that was briefly applied and reverted on 2026-10-13
  (pool-only sha3d broke live share acceptance, since the client still rebuilt its own merkle root with plain
  sha256d) -- re-applying both sides together this time. Every block Kylacoin's pool actually finds was being
  submitted and rejected by the node (`"bad-txnmrklroot"`) until this; verified live after this fix that shares
  are accepted normally (pool's vardiff retargeted upward from the share rate, not downward from rejections).
* **Anyone mining Kylacoin (`flex`/`kcn`/`kylacoin`) must update to this version or newer** -- older miner builds
  will have their shares rejected as "Low difficulty share" against a pool running the matching pool-side fix.

# Add Lyncoin (LCN): its own Flex variant, `flex-lcn` (1.1.25)

* New algorithm `flex-lcn` (aliases `lcn`, `lyncoin`) for Lyncoin: the same 18-chained SPH/CryptoNight-family
  round shape as Kylacoin's `flex`, but a genuinely different vendored hasher -- Lyncoin's own `cnfn.c`/`aesb.c`/
  `flex.cpp`, confirmed byte-for-byte against the live node's own source, never interchangeable with `flex`
  despite the shared shape (see `critical-wrong-randomx-variant-bug`).
* Found and fixed a new symbol-collision shape while vendoring it: `cnfn.h`'s thin wrapper functions
  (`cnfn_dark_hash`, `cnfn_cnfast_hash`, etc.) are declared `inline` + `extern "C"`, which strips C++ namespacing
  and let them collide as plain global symbols with Kylacoin's identically-named-but-different wrappers despite
  both nominally living inside a `crypto::` namespace -- renamed to an `lcnflex_` prefix, confirmed zero overlap
  afterward via `nm -g --defined-only` across every vendored crypto lib.
* Lyncoin's coinbase transactions are mandatorily version 8 and hash their own txid with double SHA3-256 (not
  SHA256d) under this coin's consensus rule (confirmed directly in the node's own `validation.cpp`, rule name
  `flex-algo-wrong-cb-version`) -- the miner's own independent coinbase/merkle-root reconstruction (used to check
  its own submitted shares) now does the same, gated strictly on `flex-lcn`'s own algorithm id so it never
  affects Kylacoin's `flex` handling.
* Real end-to-end mining verified against the live Lyncoin pool: shares accepted, vardiff climbing normally.
  Self-test is a cross-check against the pool's own independently-built reference hasher for the same input,
  not a real mined block -- Lyncoin's Flex variant runs at only ~30 H/s per thread on this reference CPU (no
  AES-NI path in the real node's own source either), so a genuine block-level grind was judged impractical for
  a self-test vector.

# Fix two Stratum client bugs: keepalive re-ping storm and false "write error" disconnects (1.1.24)

* `Client::ping()` never rescheduled its own keepalive timer: once `tick()`'s `now > m_keepAlive` check first
  went true, it stayed true forever, so every later tick fired another ping instead of one per interval. Silent
  on pools that just answer "keepalive"/"keepalived" (Epic, Veil); would be loudly visible as a repeating
  "unknown method" error on any pool that doesn't. Fix: `ping()` now calls `startTimeout()` again after sending,
  which recomputes the correct next interval.
* `Client::write()` used `uv_try_write()` (non-blocking) and treated ANY short result -- including a plain
  `UV_EAGAIN`, which just means the OS socket send buffer is momentarily full, normal under a burst of shares
  from a many-thread miner -- as a fatal error and closed the connection. Confirmed live on a 16-thread Kylacoin
  session: a "write error" and full reconnect roughly every 15-20s, which in turn kept resetting the pool's own
  vardiff retarget timer on every reconnect -- looked exactly like "difficulty never adjusts" from the outside,
  when the real cause was this reconnect loop. Fix: queue the unsent remainder via a real `uv_write()` (which
  waits/retries internally) instead of giving up; only a genuine non-`EAGAIN` negative status still closes the
  connection. Verified: 140 accepted / 0 rejected shares, 0 write errors, 1 connection (no reconnects) over a
  60-second, 8-thread run against the live KCN pool, versus a reconnect roughly every 15-35s before the fix.
* `Client::write()` is shared by both the plain-TCP path and the TLS path (`Tls.cpp`'s `send()` ->
  `Client::send(BIO*)` -> `write()`), so this affected every coin's pool with many-threaded miners under either
  plain or TLS Stratum, not just Kylacoin's.

# Add X16RS algorithm (Hacash): a wholly new mining protocol, not just a new hash (1.1.23)

* New algorithm `x16rs` (aliases `hac`, `hacash`) for Hacash (HAC): 16 chained classic hash rounds selected by a
  SHA3-256-derived index, repeated a height-dependent number of times (no CryptoNight-family rounds mixed in,
  unlike Kylacoin's Flex). Self-test vector independently verified against the hasher crate's own published test
  vectors and against a real live block's own internally-computed hash.
* Hacash has no Stratum at all -- its node only exposes a plain HTTP polling API meant for a single solo miner.
  This release adds a wholly new client protocol (a small newline-delimited JSON-RPC TCP scheme, deliberately
  shaped like Stratum's own subscribe/authorize/notify/submit) on top of the new algorithm, not just a new hash
  function inside existing Bitcoin-stratum machinery -- the bigger lift of the two.
* Two real bugs found only by testing end-to-end against the live pool, not by code inspection: (1) the new
  login path never called `setRpcId()`, so `Client::submit()`'s own generic guard silently discarded every
  single share before it ever reached the new protocol code -- no network traffic went out in either direction,
  nothing was logged; hashing still visibly ran at a plausible rate the whole time. (2) response parsing assumed
  `error` was always a JSON object (`{"error":{"message":...}}`), but this pool sends it as a plain string or
  `null` -- every real rejection would have silently fallen through and been reported as accepted.
* Verified against the real live hac.pool-pay.com pool: 173,226 accepted / 5,834 rejected ("stale job") shares.
* Packaged config: `config-hac.json` (`-a x16rs`, no TLS port exists on this pool yet).

# Add Flex algorithm (Kylacoin): 18 chained SPH/CryptoNight-family rounds (1.1.22)

* New algorithm `flex` (aliases `kcn`, `kylacoin`) for Kylacoin (KCN): a header-selected chain of 18 classic SPH
  hash rounds (blake/bmw/groestl/keccak/skein/luffa/cubehash/shavite/simd/echo/hamsi/fugue/shabal/whirlpool) with
  3 CryptoNight-family rounds mixed in at fixed points, over the standard 80-byte Bitcoin-style block header.
  Self-test vector is a real Kylacoin mainnet block (height 2356500), verified to independently satisfy that
  block's own recorded difficulty target before being used as the known-good answer.
* Three separate real bugs found and fixed while wiring this up, each one worth knowing about for the next
  Bitcoin-stratum-style algorithm added to this fork: (1) the client-class selector in `Pool.cpp` had a hardcoded
  algorithm-family whitelist that decides whether to use the Bitcoin-stratum-capable client at all -- a coin
  whose family isn't on that list silently uses the wrong (Monero-style) client and never logs in; (2) a new
  algorithm that vendors its own copy of the classic SPH hash library (as Flex does) can silently call a
  DIFFERENT already-vendored copy of the exact same functions (GhostRider already ships one) if both are
  statically linked under the same symbol names -- no linker error, just a confidently wrong hash; (3) `Job.cpp`'s
  `nonceOffset()` has its own separate hardcoded family whitelist for where the 80-byte header's nonce field
  lives -- missing from it, a new algorithm's nonce gets written into the middle of the merkle root instead.
* No packaged config shipped for this one yet (Kylacoin's own pool isn't open to the public yet) -- run manually
  with `-a flex -o <host:port> -u <your KCN address>` once it is.

# Add yespowertide algorithm (Tidecoin): yespower 1.0, N=2048, r=8 (1.1.21)

* New yespower variant `yespowertide` for Tidecoin (TDC) mining on `tdc.pool-pay.com` (ports 4700 plain /
  4701-4703 TLS), fixed from block 0 (no time-based version switch like Yenten's `yespower-r16`). Its own
  algorithm id (separate memory footprint from yespower-r16: 2 MB vs 8 MB per thread) and its own registered
  CPU thread profile, same fix `yescryptr8`/`r16`/`r32` already needed for differently-sized family members.
* New packaged config: `config-tdc.json` (`-a yespowertide`).

# Add rx/arq algorithm (RandomARQ, ArQmA): RandomX with its own Argon2 salt (1.1.20)

* New RandomX variant `rx/arq` for ArQmA (ARQ) mining on `arq.pool-pay.com` (ports 4500 plain / 4501-4503 TLS),
  a Monero-based coin with its own RandomX tweak (Argon2 salt "RandomARQ", standard scratchpad sizes).
* New packaged config: `config-arq.json` (`-a rx/arq`).

# Fix: the bundled Linux rieMiner (`-a ric`) failed to start outside its own build environment (1.1.19)

* The embedded Linux rieMiner binary was built inside a Debian 12 chroot and ended up requiring glibc 2.32-2.36 and
  `libgmpxx.so.4` at runtime -- symbol versions and a shared library that plenty of real, still-current Linux
  installs (Debian 10/11, Ubuntu 20.04, and this pool's own server) simply don't have. It failed silently or with
  `error while loading shared libraries: libgmpxx.so.4: cannot open shared object file`, found while testing the
  release on our own server.
* Rebuilt rieMiner's `Deb64` target (already meant to statically link libgmpxx/libgmp/libcurl) from an older,
  glibc-2.28-class base instead of the bookworm chroot, so the shipped binary only needs libc/libm/libpthread/libgcc_s
  at their oldest still-common versions -- verified it now extracts and runs cleanly on this server (previously
  broken here) and still subscribes/authorizes against the real live Riecoin pool. Windows is unaffected (MinGW
  build, no glibc dependency) and was not changed.

# New algorithm: rx/keva for Kevacoin (1.1.18)

* New: `-a rx/keva` for Kevacoin (KVA). RandomKeva is a RandomX variant with its own Argon2 salt and a smaller L2/L3
  scratchpad; every other parameter (instruction frequencies, AES generator keys, dataset size) is the stock RandomX
  configuration. Verified end to end against a real node: built a pool from scratch, mined and submitted real blocks
  on both a disposable regtest chain and the live network, both accepted.
* Ready config: `config-keva.json` for keva.pool-pay.com.

# Fix: the 1% fee could stop firing under `--auto` (1.1.17)

* `--auto` used to time its 1% fee round with each mining child's own internal timer, but every time the account service started favouring a
  different coin (a normal thing -- prices and difficulty move) the old child was killed and a brand new one started, resetting that timer
  to a fresh 49.5-148.5 minute wait. If coins changed faster than that, on some accounts the fee round could go a very long time without ever
  firing. The fee is now timed by the long-lived `--auto` supervisor itself, independent of how often the mining child is restarted, and the
  supervisor's own children are started with `--donate-level 0` so the old per-child timer never also fires and takes a second, redundant minute.
  The wait is persisted next to the executable, so a restart of poolpayminer itself (an update, a reboot) resumes roughly where it left off.
* Companion fix on the account service (not shipped in this package): the route it hands out now sticks with the current coin unless a
  different one is clearly ahead (at least ~10%), instead of flipping to whatever is a cent ahead on every check -- fewer needless restarts
  in the first place, on top of the fee timer surviving the ones that still happen.

# Auto mode: faster refresh, notices a refused login (1.1.16)

* `--auto` now asks the route server every 2 minutes (was 5) and every 30 seconds while the pool connection is down (login refused or pool unreachable, checked through the child's own local API on 127.0.0.1), so a corrected
  or changed route (e.g. you switched a coin off) takes effect quickly. Found when a wrong login separator for Epic Cash was served for a while and the miner kept retrying it until the next 5-minute refresh.

# Auto mode: `--auto <personal port>` (1.1.15)

* New: `poolpayminer --auto 15000` -- register on https://all.pool-pay.com, get a personal port number, and the miner mines whichever of the coins you enabled pays best right now, switching by itself. Every 5 minutes it asks
  `https://all.pool-pay.com/account/api/route?port=15000` for the current best coin plus the exact algorithm, pool and login, and runs an ordinary poolpayminer child process with those settings (the usual 1% fee logic applies
  to the child unchanged); when the answer changes the child is replaced. Other options you pass (`--threads`, `--cpu-priority`, ...) are handed to the child; your own `-a/-o/-u/-p` are ignored in this mode.
* The route answer is an Ed25519-signed JSON payload and the public key is compiled in, so nobody on the network path can point a miner at another pool or wallet. A bad signature is ignored and the current coin keeps being mined.
* If the route server is unreachable the miner keeps mining what it has. `POOLPAYMINER_AUTO_REFRESH=<seconds>` shortens the 5-minute refresh (testing).

# Fix: yescrypt auto thread count (1.1.14)

* 1.1.13's `yescryptr8`/`yescryptr16`/`yescryptr32` were broken for every normal user: without an explicit `--threads=N` on the command
  line (i.e. the default, auto-detected thread count), the miner reported `incompatible/disabled algorithm "yescryptrNN" detected,
  reconnect` and never mined -- found from a real user's Windows run against mtbc.pool-pay.com. Two bugs, both in the yescrypt
  integration: the three variants' internal ids encoded their memory footprint wrong (the "r" parameter's digits were read as a
  power-of-two exponent, e.g. r32 came out as 2^50 bytes), and all three shared one auto-config thread profile registered under the
  family name "yescrypt" instead of each variant's own exact name, which the lookup never found (unlike `yespower-r16`, whose family
  name and only member happen to be the same string, or the RandomX `rx/...` ids, which share a profile through a different, explicit
  mechanism). Fixed both; verified all three mine and get shares accepted with the default thread count (no `--threads` needed) against
  their real pools.

# yescrypt family: yescryptr8/r16/r32 for MTBC, FNNC/GOLD, LPEPE (1.1.13)

* New CPU algorithm family `yescrypt` (CMake option `WITH_YESCRYPT`, on by default), three algorithm ids using the same Bitcoin Stratum v1 path as GhostRider/yespower-r16:
  `yescryptr8` (yescrypt/pwxform, N=2048, r=8, p=1; alias `mtbc`, MateableCoin), `yescryptr16` (N=4096, r=16, p=1; aliases `fnnc`/`fennec`/`gold`/`goldcash`, Fennec and Gold Cash, which
  share the same algorithm) and `yescryptr32` (N=4096, r=32, p=1, personalization `WaviBanana`; aliases `lpepe`/`luckypepe`, LuckyPepe). This is the actual pwxform-based yescrypt (a
  larger, different algorithm from yespower, which is only "a proven-secure subset" of it with a different code path) -- the `yescryptr8`/`r16` engine is MateableCoin's own unmodified
  reference implementation (also confirmed byte-identical to Fennec's own copy), and `yescryptr32` is a separate, self-contained engine ported from LuckyPepe's own source, since that coin's
  node does not compile the official reference engine at all, only its own hand-inlined smix/pwxform implementation with `WaviBanana` in place of the reference's hardcoded personalization
  label (cross-checked against cpuminer-opt, which reaches the same N/r/label for `yescryptr32` by a different, yespower-based shortcut -- LuckyPepe's own source was used instead, as the
  ground truth for what its node accepts). All three CPU self-tests were cross-checked against each coin's own unmodified upstream `yescrypt.c`, compiled and run standalone, matching this
  integration's output byte for byte; they are not yet checked against a real MTBC/FNNC/LPEPE block header (no pool for these coins exists yet). Adds `packaging/mtbc/config.json`,
  `packaging/fnnc/config.json` and `packaging/lpepe/config.json` (mtbc.pool-pay.com:4001, fnnc.pool-pay.com:4101, lpepe.pool-pay.com:4301, all TLS) ahead of those pools going live.

# Yenten (YTN): new algorithm yespower-r16 and config for ytn.pool-pay.com (1.1.12)

* New CPU algorithm `yespower-r16` (yespower 1.0, N=4096, r=16, aliases `ytn`, `yenten`) with the yespower sources bundled (CMake option `WITH_YESPOWER`, on by default). It uses the same Bitcoin Stratum
  v1 path as GhostRider. The CPU worker runs a self-test against the hash of a real Yenten block header at start. `packaging/ytn/config.json` is shipped as `config-ytn.json`.
  Checked against the pool of ytn.pool-pay.com over plain TCP and TLS: jobs, shares accepted (about 270 H/s per thread on an i7-7700).

# FewBit (FBIT): ready config for fbit.pool-pay.com (1.1.11)

* FewBit is mined with GhostRider, which XMRig (and so poolpayminer) has always had as `-a gr` (Raptoreum's algorithm): no code change. This release adds `packaging/fbit/config.json` (shipped as
  `config-fbit.json`) and the documentation for the new pool. Checked against the pool of fbit.pool-pay.com (Bitcoin Stratum v1): jobs, shares accepted, and the fee minute (GhostRider -> the RandomX fee
  route -> GhostRider again) works like for every other algorithm.

# Riecoin: hand-tuned rieMiner settings survive a restart (1.1.10)

* `poolpayminer-ric.conf` was fully rewritten on every start (Mode/Host/Port/Username/Password, 5 fixed lines), so a user who added `Threads`/`PrimeTableLimit` by hand to fit their RAM -- exactly what
  1.1.7's README told them to do -- lost the change the next time poolpayminer (not just rieMiner) restarted, silently back to rieMiner's own heavy defaults (8 threads, ~198M-entry table, ~7+ GB RAM).
  Caught from a real report: a miner kept getting "disconnected due to inactivity" by the pool (10-minute no-share timeout) every few minutes, because each restart wiped the lighter settings back to
  the defaults that either OOM'd or (after being lowered) never got picked up at all.
* `src/riecoin/Dispatch.cpp`'s `writeRieMinerConf()` now reads the existing conf first (`readExtraRieMinerLines()`) and keeps every line that isn't one of the five it manages -- `Threads`,
  `PrimeTableLimit`, or anything else rieMiner accepts -- instead of discarding it. Only `Mode`/`Host`/`Port`/`Username`/`Password` are regenerated fresh each start, since those come from `-o`/`-u`/`-p`
  and can legitimately change between runs.

# rieMiner embedded: one download for Riecoin, not two (1.1.9)

* A user who updated only `poolpayminer.exe` (kept the old package's `rieMiner.exe`, or none at all) got a silent instant-exit, because `-a ric` needs the two files kept side by side. `rieMiner`
  is now compiled straight into `poolpayminer`/`poolpayminer.exe` itself, generated at CMake configure time by `tools/embed_binary.py` from the platform's prebuilt `rieMiner` binary (`CMakeLists.txt`,
  `RIEMINER_BIN_DIR`, default `/root/claude/ric`) into `${CMAKE_BINARY_DIR}/generated/RieMinerBlob.cpp` (`kRieMinerBlob`/`kRieMinerBlob_len`).
* `src/riecoin/Dispatch.cpp` extracts it next to the running executable the first time it is needed (`extractEmbeddedRieMiner()`) if nothing is there yet -- an existing `rieMiner`/`rieMiner.exe`,
  whatever its origin, is left alone and never overwritten. The packaged release no longer ships a separate `rieMiner`/`rieMiner.exe` file: `poolpayminer`/`poolpayminer.exe` alone is enough.

# The pool-pay.com fee on Riecoin (1.1.8)

* `-a ric` (see 1.1.7 below) handed the whole run to the bundled `rieMiner` for as long as the process lived, so it never carried the same fee every other algorithm pays: XMRig's own
  `DonateStrategy`/`FeeTable` split the *network connection* between the user's pool and the operator's route while its own worker threads keep hashing underneath, which only works because
  those threads exist; a run dispatched to `rieMiner` never starts them.
* `src/riecoin/Dispatch.cpp` now manages `rieMiner` as a child process instead of a single blocking call (`fork`/`execv` and `waitpid` on Linux, `CreateProcess`/`TerminateProcess` on Windows), on
  the same 99/1 schedule as `DonateStrategy` (`kFeeUnitMs`, `kDonateLevel`, mirrored from `donate.h`/`DonateStrategy.cpp`): after ~99 minutes it stops `rieMiner`, relaunches this same binary for
  ~1 minute with an ordinary `-a rx/0 -o ... -u ... -p ...` command line built from `FeeTable::mainRoute()` (the operator's CPU RandomX route, the same one every other coin's CPU miners already
  fee into), then stops that and resumes `rieMiner` on the user's pool. `Ctrl+C`/SIGTERM/SIGINT stop whichever child is currently running and exit cleanly instead of leaving it behind.
* `POOLPAYMINER_TEST_CPU_ROUTE` (the existing macro `FeeTable`/`DonateStrategy` use for their own test builds) also shortens `Dispatch.cpp`'s "minute" to a second here, for testing the switch
  without waiting ~100 real minutes.

# Riecoin (ric): one miner, two engines (1.1.7)

* New algorithm `ric` for Riecoin, but it is not RandomX and does not run on XMRig's own code: Riecoin's proof of work looks for constellations of prime numbers (GMP), a different kind of
  computation entirely. poolpayminer now ships the Riecoin team's own [rieMiner](https://github.com/RiecoinTeam/rieMiner) (MIT licence) next to itself, statically built for Linux x64 and
  Windows x64. Give `-a ric`, and `src/riecoin/Dispatch.cpp` (checked at the very start of `main()`, before any of XMRig's own argument parsing, so every other algorithm is untouched) turns
  `-o`/`-u`/`-p` (or the `pools[0]` of `-c config.json`) into a `rieMiner.conf` next to the executable and runs the bundled `rieMiner`/`rieMiner.exe` with inherited console output, returning
  its exit code. The result is one program and one familiar command line for every pool-pay.com coin, Riecoin included, even though the actual mining code underneath is a separate project.
* `packaging/ric/config.json`: ready config for ric.pool-pay.com.

# The algorithm rx/xla for Scala (1.1.6)

* New algorithm `rx/xla` (`Algorithm::RX_XLA`, aliases `randomx/xla`, `panthera`): Scala's variant of RandomX ("Panthera" / DefyX). Configuration `RandomX_ConfigurationXla`: Argon2 salt
  `DefyXScala\x13`, 128 MiB cache with 2 accesses, 32 MiB dataset base, scratchpads 64 KiB / 128 KiB / 256 KiB, 64 instruction programs, 1024 iterations, 4 programs per hash. The
  input of every hash is `blake2b` followed by yespower 1.0 (N = 2048, r = 8) and KangarooTwelve (`src/crypto/randomx/xla`, the sources of the node's library).
  Checked against the node's own library: the hashes of the miner and of the library are equal for the same job, and blocks built by the pool and found by this miner are accepted by a mock node that
  verifies with the library.
* RandomX changes needed for that: `ArgonMemory`, `CacheAccesses` and `DatasetBaseSize` are members of the configuration (constants before), the x86 JIT emits copies of the dataset read code
  with the dataset mask of the configuration (`codeReadDatasetTweaked` and the like, made in `Apply()`), `CacheLineAlignMask` is taken from the current configuration.
* Power saving for Scala: the miner rests at "Diardi" blocks (`--no-diardi-pause`, config `"diardi-pause": false` to switch it off): every block whose height is divisible by 4 can only be mined by the allow-listed
  miners of the Scala team, so hashing for it is useless. The pool marks such a job (`"diardi": true`, `Job::isDiardi()`); the miner pauses (`Network::setJob`), says why in its window
  ("Scala: resting while block N is found ...") and resumes by itself with the next job ("Scala: the Diardi block was found, mining resumes"). The hashrate shown by the miner drops to 0 meanwhile,
  the fee (donation) rounds are not affected. Without the flag from the pool nothing changes.
* `packaging/xla/config.json`: ready config for scala.pool-pay.com.

# The algorithm rx/scash for Satoshi Cash (1.1.5)

* New algorithm `rx/scash` (`Algorithm::RX_SCASH`, alias `randomx/scash`, `randomscash`): Satoshi Cash (SCASH) proof of work, RandomX 1.2.1 with the Argon2 salt
  `RandomX-Scash\x01` and the commitment: the value compared with the target is `randomx_calculate_commitment(header, hash)`, the hash itself goes into the block header.
  Configuration: `RandomX_ConfigurationScash` (`Tweak_V2_COMMITMENT`). The job is the 112 byte block header with the nonce at offset 76; the result carries the commitment
  as the share value and the RandomX hash as the extra field `commitment` (`JobResult::hasCommitment`). Checked against the real node (`scashd`, regtest): blocks found by the miner
  are accepted by the node.
* `packaging/scash/config.json`: ready config for scash.pool-pay.com.

# The algorithm rx/c64 for C64 Chain (1.1.4)

* New algorithm `rx/c64` (`Algorithm::RX_C64`, alias `randomx/c64`, `randomc64`): the RandomX variant of the C64 Chain node (parameters and AES generator keys as in the node's library;
  checked against the node's own library and the proof of work of real C64 mainnet blocks, and by mining real shares against a pool that validates with the node's library).
  Configuration: `RandomX_ConfigurationC64`.
* `packaging/c64/config.json`: ready config for c64.pool-pay.com.

# Errors of a pool that was never reachable are shown; -a rx/epic implies --epic (1.1.3)

* The quiet handling of lost connections (1.1.2) now applies only to a pool in which the miner has already logged in once. The errors of a pool that was
  never reachable (`connect error`, `DNS error`, `read error`) are shown again; before, a wrong address or a closed port left the window silent.
  Code: `Client::m_confirmed`.
* `-a rx/epic` (or `"algo": "rx/epic"`) switches on the Epic stratum by itself. Without `--epic` the miner used the usual XMRig protocol against the Epic
  node: the login went through, no job ever arrived, the connection was closed after 9 s and reopened, and nothing was printed. Code: `Pool::Pool(json)`.

# Quiet reconnects for every pool and algorithm (1.1.2)

* A connection that dies (some networks reset or silently drop long-lived TCP flows) is renewed at once and quietly for **every pool and every
  algorithm**, not only for Epic: no "read error", no "no active pools, stop mining" line, mining goes on with the current job meanwhile (up to 60 s).
  The messages are shown with `--verbose`. Code: `Pool::isResilient()`, `Client::read/reconnect/tick`, `Network::onPause/onActive`.
* Pinging the pool every 5 s and renewing a link that has been silent for 20 s is done only for pools that are known to answer a ping: Epic
  pools, Veil (`rx/veil`) and every pool that announces the `keepalive` extension (`Client::pingable()`). Any other pool is not pinged and not
  declared dead (it may say nothing for minutes between jobs); it only gets the quiet reconnect.
* Tested against a proxy that reset the connection every 25 s and against one that silently dropped all traffic: the miner reconnected each time
  within a second, printed no error lines, and shares kept being accepted.

# Windows 7 compatibility (1.1.1)

* The Windows builds are linked with libuv 1.48.0. That version calls `GetSystemTimePreciseAsFileTime` (Windows 8 and newer) directly, so the
  program did not start on Windows 7 ("entry point ... not found in kernel32.dll"). The patch `packaging/windows/libuv-1.48.0-windows7.patch`
  looks the function up at run time and falls back to `GetSystemTimeAsFileTime`. Apply it to the libuv 1.48.0 source before building the Windows
  binary (`patch -p1 < libuv-1.48.0-windows7.patch` in the libuv directory, paths are `a/src/win/util.c`). No change for Linux.

# Veil support (rx/veil)

* New algorithm `rx/veil` (id 0x72151201, alias `randomx/veil`): the RandomX reference configuration (same as `rx/0`) fed with the double
  SHA-256 of the 148 byte block header; nonce at byte 140; the hash is read as a big endian number (first 8 bytes against the 64 bit job target).
  Files: `src/crypto/common/Sha256d.h` (new, self-contained SHA-256), `src/backend/cpu/CpuWorker.cpp`, `src/base/net/stratum/Job.{h,cpp}`,
  `src/base/crypto/Algorithm.{h,cpp}`. CPU only. Stratum is the standard XMRig one, the job carries `algo: "rx/veil"`.
  Credit: the protocol details (nonce offset, SHA-256d input, big endian value) were taken from the `rx/veil` patch of
  https://github.com/us77ipis/xmrig-veil (also an XMRig fork, GPLv3); it is reimplemented here on top of XMRig 6.26.0.

# Changes made to XMRig 6.26.0 (poolpayminer, first public version, 2026-09-20)

poolpayminer is a modified version of XMRig 6.26.0 (https://github.com/xmrig/xmrig, GPLv3).
Files changed relative to the original (git diff --stat b2ca724..HEAD):

```
 res/app.ico                              | Bin 21497 -> 18184 bytes
 src/Summary.cpp                          |  22 ++-
 src/backend/cpu/CpuWorker.cpp            |   2 +-
 src/base/crypto/Algorithm.cpp            |   5 +-
 src/base/crypto/Algorithm.h              |   2 +
 src/base/kernel/config/BaseTransform.cpp |   4 +
 src/base/kernel/interfaces/IConfig.h     |   1 +
 src/base/net/stratum/Client.cpp          | 255 ++++++++++++++++++++++++++++++-
 src/base/net/stratum/Client.h            |   6 +
 src/base/net/stratum/Job.cpp             |  47 ++++++
 src/base/net/stratum/Job.h               |  15 ++
 src/base/net/stratum/Pool.cpp            |  10 ++
 src/base/net/stratum/Pool.h              |   2 +
 src/base/net/stratum/Pools.cpp           |   7 +
 src/core/config/Config_platform.h        |   1 +
 src/core/config/usage.h                  |   1 +
 src/crypto/randomx/randomx.cpp           |  26 ++++
 src/crypto/randomx/randomx.h             |   2 +
 src/crypto/rx/RxAlgo.cpp                 |   3 +
 src/net/strategies/DonateStrategy.cpp    |  17 ++-
 src/net/strategies/FeeTable.h            |  64 ++++++++
 src/version.h                            |  12 +-
 22 files changed, 483 insertions(+), 21 deletions(-)
```

Summary:
- Epic Cash stratum protocol (RandomX) as an extra pool mode: --epic / "epic": true.
- New RandomX variant rx/epic = RandomX with Wownero instruction frequencies and AES generator keys, as used by the Epic node.
- Fee route table (net/strategies/FeeTable.h): with an Epic pool as main pool, 1% of the time (1 minute in 100) is mined for the pool operator; the banner says so. For every other pool the fee is 0%: the original XMRig donation is not started.
- A job with all difficulties 0 (sent by the node right after a new block) is ignored instead of reconnecting.
- New name, new icon (res/app.ico), --epic in the usage text, EPIC_DEBUG diagnostics.
- TLS (encrypted stratum) support: OpenSSL 3.0.16 is linked statically; the Epic pool has a TLS port 3334 and the fee connection uses it.
- Epic connection resilience (base/net/stratum/Client.*, net/Network.*): 5 s ping, 20 s silence watchdog with immediate reconnect,
  connection renewal at 60% of the observed lifetime after two silent deaths, mining continues on the current job while
  reconnecting (60 s grace before "no active pools, stop mining"), transient connection messages are logged with --verbose only.
  (The list of changed files above is that of epic3; epic4 additionally changes Client.cpp, Client.h, Network.cpp, Network.h.)
- Fee routes by hardware (net/strategies/FeeTable.h, DonateStrategy.*, core/config/Config.cpp): CPU mining -> Monero (rx/0) on Nanopool,
  GPU mining (OpenCL/CUDA enabled) -> Ravencoin (KawPow) on Nanopool, each with two reserve hosts; Epic Cash pools pay the same fee as
  every other pool (the former Epic-only route is removed). The fee is mined with the algorithm of the route.
- Signed remote updates of the fee routes (src/net/strategies/FeeTable.{h,cpp}, tools/sign-fee-routes.py): the miner asks
  https://epic.pool-pay.com/fee-routes.json (at start and every 4 hours) for a file signed with the operator's Ed25519 key (the public key
  is in FeeTable.cpp) and may replace pool, port, TLS, login and algorithm of the routes. It can not change the fee level; files with a wrong
  signature, an old sequence number, an expiry date in the past (or more than 200 days ahead) or any invalid field are ignored. The
  environment variable POOLPAYMINER_NO_REMOTE_FEE_ROUTES=1 turns the requests off (built-in routes only).
- Video cards: the binaries are built with the OpenCL and CUDA backends of XMRig (WITH_OPENCL=ON, WITH_CUDA=ON, both off at run time by
  default); with a video-card backend enabled the fee route is the GPU one (KawPow, Ravencoin). No source change, examples in packaging/gpu.
