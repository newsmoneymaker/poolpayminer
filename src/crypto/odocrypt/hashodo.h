#ifndef HASH_ODO
#define HASH_ODO

#include <stdint.h>
#include <string.h>
#include <cassert>
#include "odocrypt.h"
#include "keccakp800.h"

namespace xmrig {
namespace odo {

// Same padding/Keccak glue as the key-based overload below, but takes an ALREADY-CONSTRUCTED OdoCrypt.
// OdoCrypt's constructor regenerates its entire 84-round sbox/pbox/rotation/round-key schedule from the
// key via OdoRandom's LCG -- real DigiByte consensus only ever changes this once per 10-day epoch
// (nOdoShapechangeInterval), so a miner hashing many nonces against the SAME job must reuse one instance
// across every hash, not reconstruct it per call (reconstructing per-hash was measured to make even a
// 1M-hash benchmark run for minutes instead of seconds -- see the caching wrapper in CpuWorker.cpp).
inline void HashOdo(const unsigned char* begin, size_t len, const OdoCrypt &cipherSchedule, unsigned char out32[32])
{
    char cipher[ODO_KeccakP800_stateSizeInBytes] = {};

    assert(len <= (size_t)OdoCrypt::DIGEST_SIZE);
    assert(OdoCrypt::DIGEST_SIZE < ODO_KeccakP800_stateSizeInBytes);
    memcpy(cipher, begin, len);
    cipher[len] = 1;

    cipherSchedule.Encrypt(cipher, cipher);
    KeccakP800_Permute_12rounds(cipher);
    memcpy(out32, cipher, 32);
}


// 32-byte hash output, little-endian storage (matches uint256's byte layout). Convenience overload that
// builds a fresh OdoCrypt(key) every call -- fine for test vectors / one-off hashes, NOT for mining (see
// the cached overload above): this is noticeably the more expensive half of the whole hash.
inline void HashOdo(const unsigned char* begin, size_t len, uint32_t key, unsigned char out32[32])
{
    HashOdo(begin, len, OdoCrypt(key), out32);
}

} // namespace odo
} // namespace xmrig

#endif
