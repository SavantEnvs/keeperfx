/* Fuzzes the RNC (Rob Northern) unpacker, src/bflib_dernc.c, the way LbFileLoadAtMax() runs it on every
 * tile set file the game loads (src/kfx/tilesets/TileSetLoader.cpp, src/engine_textures.c; those files are
 * user-replaceable through mods and per-campaign data dirs).
 *
 * LbFileLoadAtMax() reads the file into a TILE_SET_LETTER_BYTES buffer, rejects a file over that size or an
 * RNC header whose packed size reaches past what was read (its own preconditions, repeated below), then
 * UnpackM1() callocs the header's unpacked size and calls rnc_unpack(). The packed/unpacked CRC16 is not a
 * security boundary (anyone writing a file can compute it), so the harness passes upstream's own
 * RNC_IGNORE_PACKED_CRC_ERROR | RNC_IGNORE_UNPACKED_CRC_ERROR flags: every other check in rnc_unpack()
 * stays on, and mutated inputs reach the Huffman decoder instead of all failing the checksum.
 * State: the input buffer is cleared and the output freshly calloc'd per input; the CRC table rnc_crc()
 * builds once is constant. */
#include "pre_inc.h"
#include "bflib_dernc.h"
#include "kfx/tilesets/TileSetLoader.h"
#include "post_inc.h"

#include <arpa/inet.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *letter_buf;

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    letter_buf = (unsigned char *)malloc(TILE_SET_LETTER_BYTES);
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    uint32_t sig, unpacked_size, packed_size;
    if ((size < RNC_HEADER_LEN) || (size > TILE_SET_LETTER_BYTES))
        return -1;                        /* LbFileLoadAtMax: disklength > max_len -> TooLarge */
    memcpy(&sig, data, 4);
    if (sig != RNC_SIGNATURE)
        return -1;                        /* UnpackM1: not RNC -> loaded as-is, nothing decoded */
    memcpy(&unpacked_size, data + 4, 4);
    memcpy(&packed_size, data + 8, 4);
    unpacked_size = ntohl(unpacked_size);
    packed_size = ntohl(packed_size);
    if (unpacked_size > TILE_SET_LETTER_BYTES)
        return -1;                        /* LbFileLoadAtMax: filelength (RNC unpacked size) > max_len */
    if (packed_size > (uint32_t)(size - RNC_HEADER_LEN))
        return -1;                        /* LbFileLoadAtMax: packed size past what was read -> BadPack */

    memset(letter_buf, 0, TILE_SET_LETTER_BYTES);
    memcpy(letter_buf, data, size);
    void *unpacked = calloc(unpacked_size ? unpacked_size : 1, 1);
    if (unpacked == NULL)
        return 0;
    (void)rnc_unpack(letter_buf, unpacked, RNC_IGNORE_PACKED_CRC_ERROR | RNC_IGNORE_UNPACKED_CRC_ERROR);
    free(unpacked);
    return 0;
}
