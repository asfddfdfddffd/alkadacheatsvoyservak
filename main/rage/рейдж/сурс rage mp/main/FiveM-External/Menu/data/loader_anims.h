#pragma once
#include <cstddef>

namespace loader_anims
{
    struct FrameData {
        const unsigned char* data;
        size_t size;
    };

    extern const FrameData process_loading_frames[];
    extern const size_t process_loading_count;

    extern const FrameData driver_loaded_frames[];
    extern const size_t driver_loaded_count;

    extern const FrameData error_frames[];
    extern const size_t error_count;
}
