#pragma once

#include "SkinSpec.hpp"
#include <cstdio>

inline SkinSpec parseBundledSkin(const char* bytes, size_t size, const char* id, const SkinSpec& fallback) {
    SkinSpec skin;
    std::string error;
    if (bytes && SkinSpec::parse(std::string(bytes, size), skin, error)) {
        skin.id = id;
        skin.builtIn = true;
        return skin;
    }
    std::fprintf(stderr, "Could not load bundled skin %s: %s\n", id, error.c_str());
    return fallback;
}
