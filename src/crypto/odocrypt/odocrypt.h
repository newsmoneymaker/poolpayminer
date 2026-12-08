// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2018 The DigiByte developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
//
// 1:1 port of DigiByte-Core/digibyte src/crypto/odocrypt.h (develop branch,
// fetched 2026-12-08), verified against the project's own test vectors.
#ifndef ODO_CRYPT
#define ODO_CRYPT

#include <stdint.h>

namespace xmrig {
namespace odo {

class OdoCrypt
{
public:
    // Block size, in bytes
    const static int DIGEST_SIZE = 80;

private:
    // Number of rounds.
    const static int ROUNDS = 84;
    const static int SMALL_SBOX_WIDTH = 6;
    const static int LARGE_SBOX_WIDTH = 10;
    const static int PBOX_SUBROUNDS = 6;
    const static int PBOX_M = 3;
    const static int INV_PBOX_M = 7;
    const static int ROTATION_COUNT = 6;
    const static int WORD_BITS = 64;

    const static int DIGEST_BITS = 8*DIGEST_SIZE;
    const static int STATE_SIZE = DIGEST_BITS / WORD_BITS;
    const static int SMALL_SBOX_COUNT = DIGEST_BITS / (SMALL_SBOX_WIDTH + LARGE_SBOX_WIDTH);
    const static int LARGE_SBOX_COUNT = STATE_SIZE;

public:
    OdoCrypt(uint32_t key);

    void Encrypt(char cipher[DIGEST_SIZE], const char plain[DIGEST_SIZE]) const;

    // test-only, proves that this really is a permutation function
    void Decrypt(char plain[DIGEST_SIZE], const char cipher[DIGEST_SIZE]) const;

private:
    struct Pbox
    {
        uint64_t mask[PBOX_SUBROUNDS][STATE_SIZE/2];
        int rotation[PBOX_SUBROUNDS-1][STATE_SIZE/2];
    };

    uint8_t Sbox1[SMALL_SBOX_COUNT][1 << SMALL_SBOX_WIDTH];
    uint16_t Sbox2[LARGE_SBOX_COUNT][1 << LARGE_SBOX_WIDTH];
    Pbox Permutation[2];
    int Rotations[ROTATION_COUNT];
    uint16_t RoundKey[ROUNDS];

    static void Unpack(uint64_t state[STATE_SIZE], const char bytes[DIGEST_SIZE]);
    static void Pack(const uint64_t state[STATE_SIZE], char bytes[DIGEST_SIZE]);

    static void PreMix(uint64_t state[STATE_SIZE]);

    static void ApplySboxes(
        uint64_t state[STATE_SIZE],
        const uint8_t sbox1[SMALL_SBOX_COUNT][1 << SMALL_SBOX_WIDTH],
        const uint16_t sbox2[LARGE_SBOX_COUNT][1 << LARGE_SBOX_WIDTH]);

    static void ApplyMaskedSwaps(uint64_t state[STATE_SIZE], const uint64_t mask[STATE_SIZE/2]);
    static void ApplyWordShuffle(uint64_t state[STATE_SIZE], int m);
    static void ApplyPboxRotations(uint64_t state[STATE_SIZE], const int rotation[STATE_SIZE/2]);

    static void ApplyPbox(uint64_t state[STATE_SIZE], const Pbox& perm);
    static void ApplyInvPbox(uint64_t state[STATE_SIZE], const Pbox& perm);

    static void ApplyRotations(uint64_t state[STATE_SIZE], const int rotations[ROTATION_COUNT]);
    static void ApplyRoundKey(uint64_t state[STATE_SIZE], int roundKey);
};

} // namespace odo
} // namespace xmrig

#endif
