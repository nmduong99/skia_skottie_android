/*
 * wmotion-render: PNG output with one fixed set of encoder options and no variable metadata, so
 * identical pixels give identical bytes.
 */

#ifndef WMOTION_RENDER_PNG_H
#define WMOTION_RENDER_PNG_H

#include "include/core/SkPixmap.h"

#include <string>

namespace wmr {

// Premultiplied input is written unpremultiplied, as PNG requires; opaque input is written RGB.
bool WritePng(const std::string& path, const SkPixmap& pixels);

}  // namespace wmr

#endif  // WMOTION_RENDER_PNG_H
