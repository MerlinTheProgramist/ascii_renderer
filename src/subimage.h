#pragma once
#include <Vector2.hpp>
#include <raylib.h>

#include "cell_hash.h"

struct SubImage{
    const Image& im;
    const raylib::Vector2 pos;
    const raylib::Vector2 size;

    SubImage(Image& im)
        :im{im}
        ,pos{0,0}
        ,size{static_cast<float>(im.width), static_cast<float>(im.height)}
    {}
    SubImage(Image& im, raylib::Vector2 pos, raylib::Vector2 size)
        :im{im}
        ,pos{pos}
        ,size{size}
    {}
    Color GetColor(int x, int y) const{
        return GetImageColor(im, pos.x+x, pos.y+y);
    }
};

