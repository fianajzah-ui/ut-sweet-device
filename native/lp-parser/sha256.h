/* SHA-256 minimal (public domain style) untuk validasi checksum LP Metadata.
 * Tanpa dependency eksternal. */
#ifndef LP_SHA256_H
#define LP_SHA256_H
#include <stddef.h>
#include <stdint.h>
#define LP_SHA256_DIGEST_LEN 32
void lp_sha256(const uint8_t *data, size_t len, uint8_t out[LP_SHA256_DIGEST_LEN]);
#endif
