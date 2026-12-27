// Optional private backend for _clip_warp.py. Compile separately with Signalsmith Stretch.
#include <signalsmith-stretch.h>
#include <algorithm>
#include <cmath>
#include <vector>

#if defined(_WIN32)
#define OSTF_LOCAL_EXPORT extern "C" __declspec(dllexport)
#else
#define OSTF_LOCAL_EXPORT extern "C" __attribute__((visibility("default")))
#endif

using Processor = signalsmith::stretch::SignalsmithStretch<float>;
static_assert(Processor::version[0] == 1 && Processor::version[1] == 3 && Processor::version[2] == 2);

// Interleaved float input and output. positions has length + 1 source offsets,
// or is null for a fixed-duration transposition starting at sourceOffset.
OSTF_LOCAL_EXPORT int ostf_private_stretch_132_v1(
    const float* input, int frames, int channels, int rate, int transpose,
    int sourceOffset, const double* positions, int length, float* output) noexcept {
    if (!input || !output || frames < 1 || frames > 8388608 || length < 1 || length > 8388608 ||
        channels < 1 || channels > 2 || rate < 8000 || rate > 192000 ||
        transpose < -24 || transpose > 24 || sourceOffset < 0 ||
        (!positions && sourceOffset > frames - length)) return 1;
    try {
        if (positions) {
            for (int i = 0; i <= length; ++i)
                if (!(positions[i] >= 0 && positions[i] <= frames) ||
                    (i && positions[i] < positions[i-1])) return 1;
        }
        Processor processor(0L);
        processor.presetDefault(channels, static_cast<float>(rate));
        processor.setTransposeSemitones(static_cast<float>(transpose));
        auto cursor = [&](int index) {
            const int bounded = std::min(index, length);
            const double frame = positions ? positions[bounded] : sourceOffset + bounded;
            return static_cast<int>(std::llround(frame)) + (index - bounded);
        };
        // Planar scratch with a silent tail for lookahead across the source end.
        const int origin = cursor(0);
        const int extent = cursor(length + processor.outputLatency()) + processor.inputLatency() + 1 - origin;
        std::vector<float> samples(size_t(extent)*channels, 0.f);
        for (int ch = 0; ch < channels; ++ch)
            for (int i = 0; i < std::min(extent, frames-origin); ++i)
                samples[ch*extent+i] = input[(origin+i)*channels+ch];
        const float* read[2]{};
        float block[2][256];
        float* write[]{block[0], block[1]};
        int consumed = cursor(0);
        for (int offset = 0, n = 0;;) {
            const int until = cursor(offset + n + processor.outputLatency()) + processor.inputLatency();
            if (until < consumed || until - origin >= extent) return 2;
            for (int ch = 0; ch < channels; ++ch)
                read[ch] = samples.data() + ch*extent + (consumed-origin);
            if (n == 0) {
                processor.outputSeek(read, until-consumed);
            } else {
                processor.process(read, until-consumed, write, n);
                for (int i = 0; i < n; ++i)
                    for (int ch = 0; ch < channels; ++ch) {
                        if (!std::isfinite(block[ch][i])) return 3;
                        output[(offset+i)*channels+ch] = block[ch][i];
                    }
            }
            consumed = until;
            offset += n;
            if (offset == length) return 0;
            n = std::min(256, length-offset);
        }
    } catch (...) {
        return 4;
    }
}
