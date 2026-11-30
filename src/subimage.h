#pragma once
#include <Image.hpp>
#include <Vector2.hpp>
#include <libavutil/frame.h>

#include "cell_hash.h"

template<typename ImageT>
struct SubImage{
    const ImageT& im;
    const int pos_x, pos_y;
    const int width, height;

    SubImage(ImageT& im)
        :im{im}
        ,pos_x{0}, pos_y{0}
        ,width{im.width}, height{im.height}
    {}
    SubImage(const ImageT& im, int x, int y, int w, int h)
        :im{im}
        ,pos_x{x}, pos_y{y}
        ,width{w}, height{h}
    {}

    Color GetColor(int x, int y) const = delete;
};
    

template<>
Color SubImage<raylib::Image>::GetColor(int x, int y) const{
    return GetImageColor(im, pos_x+x, pos_y+y);
}

template<>
Color SubImage<Image>::GetColor(int x, int y) const{
    return GetImageColor(im, pos_x+x, pos_y+y);
}

template<>
Color SubImage<AVFrame>::GetColor(int x, int y) const{

    // uint8_t r = y + 1.402 * (v - 128);
    // uint8_t g = y - 0.3441 * (u - 128) - 0.7141 * (v - 128);
    // uint8_t b = y + 1.772 * (u - 128);

    uint8_t* pixel = &im.data[0][(pos_x+x + (pos_y+y) * im.width)*3];
    return Color{pixel[0], pixel[1], pixel[2], 255};
}



