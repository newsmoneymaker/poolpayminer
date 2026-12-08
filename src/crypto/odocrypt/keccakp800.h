#ifndef KECCAKP800_H
#define KECCAKP800_H

#define ODO_KeccakP800_stateSizeInBytes 100

namespace xmrig {
namespace odo {

void KeccakP800_Permute_12rounds(void *state);

} // namespace odo
} // namespace xmrig

#endif
