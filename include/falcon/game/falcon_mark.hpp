#pragma once

#include <cstddef>

namespace falcon {

// The Falcon mark alone (resources/falcon_mark.png, the red "F" on nothing at all), packed into the program at
// build time by tools/make_blob.cpp: every screen that draws it gets it from here, so no loose file is needed
// beside the executable. Decode it with falcon::decodePng.
extern const unsigned char kFalconMarkPng[];
extern const std::size_t kFalconMarkPngSize;

}  // namespace falcon
