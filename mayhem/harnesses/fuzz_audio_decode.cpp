/* Fuzzes KeeperFX's audio decoder front end (src/kfx/audio/AudioDecoder.cpp, AudioFormats.cpp) over the
 * bundled dr_wav / dr_flac / dr_mp3 / stb_vorbis decoders: the path mod music and sound files take.
 * open_audio_memory picks the format from the header; the harness then reads every frame (capped), rewinds
 * and reads again, as the stream player does when it loops a track. */
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "kfx/audio/AudioDecoder.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    std::string error;
    std::unique_ptr<kfx::audio::AudioDecoder> dec = kfx::audio::open_audio_memory(data, size, error);
    if (!dec)
        return 0;
    static float buf[4096 * 2];
    const uint32_t frames_per_read = 4096;
    uint64_t total = 0;
    (void)dec->sample_rate();
    (void)dec->channels();
    /* Frame cap: a header may declare an endless stream of silence; bound the work per input. */
    while (total < (1u << 20))
    {
        uint32_t got = dec->read(buf, frames_per_read);
        if (got == 0)
            break;
        total += got;
    }
    if (dec->rewind())
        (void)dec->read(buf, frames_per_read);
    return 0;
}
