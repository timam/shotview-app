// One bounded VC-5 tile per process. The SDK uses global state, and malformed
// streams must not take down the viewer or interfere with concurrent thumbnails.
#include "common.h"
#include "vc5_decoder.h"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static void *allocate(size_t bytes)
{
    static size_t remaining = 512u * 1024 * 1024;
    if (bytes > remaining)
        exit(1);
    remaining -= bytes;
    void *block = malloc(bytes);
    if (!block && bytes)
        exit(1);
    return block;
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 1;
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    const size_t length = strtoul(argv[2], NULL, 10);
    if (length < 32 || length > 64u * 1024 * 1024)
        return 1;
    gpr_buffer tile = {allocate(length), length};
    if (fread(tile.buffer, 1, length, stdin) != length)
        return 1;

    vc5_decoder_parameters params;
    vc5_decoder_parameters_set_default(&params);
    params.mem_alloc = allocate;
    params.mem_free = free;
    params.pixel_format = strcmp(argv[1], "gbrg") == 0 ? VC5_DECODER_PIXEL_FORMAT_GBRG_12
                                                       : VC5_DECODER_PIXEL_FORMAT_RGGB_14;
    const bool preview = strcmp(argv[1], "preview") == 0;
    gpr_buffer raw = {0};
    gpr_rgb_buffer rgb = {0};
    const CODEC_ERROR result = vc5_decoder_process(&params, &tile, preview ? NULL : &raw,
                                                  preview ? &rgb : NULL);
    free(tile.buffer);
    if (result != CODEC_ERROR_OKAY)
        return 1;
    void *pixels = preview ? rgb.buffer : raw.buffer;
    size_t size = preview ? rgb.size : raw.size;
    if (!pixels || !size || size > 128u * 1024 * 1024)
        return 1;
    const bool ok = fwrite(pixels, 1, size, stdout) == size;
    free(pixels);
    return ok ? 0 : 1;
}
