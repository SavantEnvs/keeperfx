/* mayhem/test.sh helper: loads a file the way the game loads a tile set letter (LbFileLoadAtMax, CRC checks
 * on) and writes the unpacked bytes to stdout. Exit status 1 when the loader returns an error. */
#include "pre_inc.h"
#include "bflib_dernc.h"
#include "kfx/tilesets/TileSetLoader.h"
#include "post_inc.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    unsigned char *buf = (unsigned char *)malloc(TILE_SET_LETTER_BYTES);
    if (buf == NULL)
        return 2;
    long n = LbFileLoadAtMax(argv[1], buf, TILE_SET_LETTER_BYTES);
    if (n < 0) {
        fprintf(stderr, "LbFileLoadAtMax(%s) = %ld\n", argv[1], n);
        return 1;
    }
    fwrite(buf, 1, (size_t)n, stdout);
    free(buf);
    return 0;
}
