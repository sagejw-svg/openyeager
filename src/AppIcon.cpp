// SPDX-License-Identifier: GPL-3.0-or-later
#include "AppIcon.h"

#include <SDL3/SDL.h>

namespace
{

#include "AppIconPng.inc"

} // namespace

namespace yeager
{

SDL_Surface* loadAppIcon()
{
    SDL_IOStream* stream = SDL_IOFromConstMem(kAppIconPng, kAppIconPngSize);
    if (!stream)
    {
        return nullptr;
    }
    return SDL_LoadPNG_IO(stream, true);
}

} // namespace yeager
