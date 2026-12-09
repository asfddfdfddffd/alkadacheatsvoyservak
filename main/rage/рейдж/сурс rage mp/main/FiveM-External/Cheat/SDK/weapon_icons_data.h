#pragma once
#include <cstdint>
#include <cstddef>

struct EmbeddedWeaponIcon {
    uint32_t hash;
    uint32_t offset;
    uint32_t size;
};

namespace weapon_icons_data {
    extern const EmbeddedWeaponIcon k_icons[];
    extern const size_t k_icons_count;
    extern const unsigned char k_blob[];
    extern const size_t k_blob_size;
}
