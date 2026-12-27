#pragma once

#include <cglm/struct/ivec4.h>


class Drawable
{
public:
    virtual ~Drawable() = default;

    virtual void draw(const ivec4s& viewport) noexcept = 0;
};