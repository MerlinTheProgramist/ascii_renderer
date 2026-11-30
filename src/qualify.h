#pragma once
#include <Vector2.hpp>
#include <cassert>
#include <functional>
#include <iostream>
#include <raylib-cpp.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include <raylib.h>
#include <array>
#include <unordered_map>
#include <utility>

#include "cxmath.h"
#include "subimage.h"
#include "coloring.h"
#include "cell_hash.h"

template <std::size_t N, class F>
constexpr auto array_from_fn(F&& f) {
    using T = decltype(f(std::size_t{}));

    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        return std::array<T, N>{f(Is)...};
    }(std::make_index_sequence<N>{});
}

constexpr float radius(float k,size_t n,float b){
    if(k>n-b)
        return 1; // put on the boundary
    else
        return csqrtf((k-1.0f/2)/(n-(b+1)/2)); // apply square root
}

template<size_t N, float alpha=1.0f>
constexpr auto sunflower(){
    constexpr float b = croundf(alpha*csqrtf(static_cast<float>(N))); // number of boundary points
    constexpr float phi = (csqrtf(5)+1)/2;                               // golden ratio
    return array_from_fn<N>([](size_t i){
        size_t k = 1+i;
        float r = radius(k,N,b);
        float theta = 2*PI*k/cpowfu(phi, 2);
        return raylib::Vector2{r*ccos(theta), r*csin(theta)};
    });
}


template<size_t N>
constinit std::array<raylib::Vector2, N> samples_pattern = (N<=4)
    ? array_from_fn<N>([](size_t i){return raylib::Vector2{csin(i*2*PI/N)*4.0f/9, ccos(i*2*PI/N)*4.0f/9};})
    : sunflower<N>();


struct QualifyOptions{
  bool externalSampling{false};
  bool boudaryChecks{false};
  bool increaseContrast{false};
  bool debugDraw{false};
};

template<size_t N, typename T>
cell_hash_t im_qualify(const QualifyOptions OPTIONS, const SubImage<T> im){

    constexpr float OFFSET = 0.15;
    const float RAD = 0.85*im.width/3;


    // multiply pattern by radius
    std::array<raylib::Vector2, N> samples{}; 
    std::transform(samples_pattern<N>.begin(), samples_pattern<N>.end(), samples.begin(), std::bind(std::multiplies{}, std::placeholders::_1, RAD));

    cell_hash_t sampling_vec{0};
    cell_hash_t external_sampling_vec{0};


    for(size_t i=0;i<CELL_HASH_W;++i){
        const int x = RAD + (im.width - 2*RAD) * i,
                  x_ext = (i==0) ? -RAD : (i==CELL_HASH_W-1) ? im.width+RAD : im.width/(CELL_HASH_W-1);
        for(size_t j=0;j<CELL_HASH_H;++j){
            const int y = RAD + j*(float)(im.height-(2-OFFSET)*RAD)/2 - i*RAD*OFFSET,
                      y_ext = (j==0) ? -RAD : (j==CELL_HASH_H-1) ? im.height+RAD : im.height/(CELL_HASH_H-1);
                            
            size_t sample_n = 0;
            for(const auto& sp : samples){                
                int sample_x = sp.x + x, sample_y = sp.y + y;
                if(OPTIONS.boudaryChecks && (0 > sample_x || sample_x >= im.width || 0 > sample_y || sample_y >= im.height))
                    continue;

                sampling_vec[i*CELL_HASH_H + j] += rgba_to_luminance(im.GetColor(sample_x, sample_y));
                sample_n += 1;

                if(OPTIONS.externalSampling){
                    // calculate positions of external sampling circles
                    external_sampling_vec[i*CELL_HASH_H + j] += rgba_to_luminance(im.GetColor(x_ext + sp.x, y_ext + sp.y));
                }
            }
            
            if(sample_n > 0){
                sampling_vec[i*CELL_HASH_H + j] /= sample_n;
                external_sampling_vec[i*CELL_HASH_H + j] /= sample_n;
            }
        }
    }        

    #ifdef DEBUG
    if(sampling_vec[0] > 0 || sampling_vec[1] > 0 || sampling_vec[2] > 0 || sampling_vec[3] > 0 || sampling_vec[4] > 0 || sampling_vec[5] > 0){
        for(size_t i=0;i<CELL_HASH_W;++i){
            const float x = RAD + (im.width - 2*RAD) * i,
                        x_ext = (i==0) ? -RAD : (i==CELL_HASH_W-1) ? im.width+RAD : im.width/(CELL_HASH_W-1);
            for(size_t j=0;j<CELL_HASH_H;++j){
                const float y = RAD + j*(float)(im.height-(2-OFFSET)*RAD)/2 - i*RAD*OFFSET,
                            y_ext = (j==0) ? -RAD : (j==CELL_HASH_H-1) ? im.height+RAD : im.height/(CELL_HASH_H-1);
                DrawRectangleLinesEx({static_cast<float>(im.pos_x),static_cast<float>(im.pos_y), static_cast<float>(im.width), static_cast<float>(im.height)}, 1.f, BLUE);
                DrawCircleLines(im.pos_x+x,im.pos_y+y,RAD, PINK);
                DrawCircle(im.pos_x+x,im.pos_y+y,RAD,{(uint8_t)(255*sampling_vec[i*CELL_HASH_H+j]), (uint8_t)(255*sampling_vec[i*CELL_HASH_H+j]), (uint8_t)(255*sampling_vec[i*CELL_HASH_H+j]), 255});
                for(raylib::Vector2 sample : samples){
                    sample += {x, y};
                    if(OPTIONS.boudaryChecks && (0 > sample.x || sample.x >= im.width || 0 > sample.y || sample.y >= im.height))
                        continue;
                    DrawPixel(im.pos_x+sample.x,im.pos_y+sample.y, im.GetColor(sample.x, sample.y));
                }

                if(OPTIONS.externalSampling){
                    DrawCircleLines(im.pos_x+x_ext,im.pos_y+y_ext,RAD, PINK);
                    DrawCircle(im.pos_x+x_ext,im.pos_y+y_ext,RAD,raylib::Vector4::One()*255*external_sampling_vec[i*CELL_HASH_H+j]);
                }
            }
        }
    }
    #endif

    if(OPTIONS.increaseContrast){
        if(OPTIONS.externalSampling)
            enchance_contrast_with_external(sampling_vec, external_sampling_vec, 4);
        else
            enchance_contrast(sampling_vec, 4);
    }

    return sampling_vec;
}

cell_hash_t char_qualify(char c, const Font& font, bool invert=false){
    constexpr int PT = 10;

    #ifdef DEBUG
        BeginDrawing();
    #endif
        
    char str[2] = {c, 0};


    Image letter = ImageTextEx(font, str, font.baseSize*PT, 0, WHITE);

    if(invert){
        ImageAlphaClear(&letter, BLACK, 0.01);
        ImageColorInvert(&letter);
    }

    QualifyOptions qualify_options {.boudaryChecks=true};
    #ifdef DEBUG
        qualify_options.debugDraw = true;
        BeginDrawing();
        Texture2D tex = LoadTextureFromImage(letter);;
        DrawTexture(tex, 0,0,WHITE);
        ClearBackground(DARKGRAY);
    #endif 

    auto pos = im_qualify<500>(qualify_options, SubImage(letter));

    #ifdef DEBUG
        int h = letter.height, w = letter.width;
            DrawText(TextFormat("h=%i,w=%i", h, w), 10, 10, 10, RED);
        EndDrawing();

        printf("'%c' = {", c);
        std::ranges::copy(pos, std::ostream_iterator<float>{std::cout, ", "});
        printf("}\n");
    #endif

    return pos;
}


using a = std::hash<std::array<float, 2>>;
struct CharacterMap{
    struct ArrayHasher{
        using PackType = uint16_t;
        template<size_t N>
        std::size_t operator()(const std::array<float, N>& v) const{
            std::size_t h = 0;
            for(auto e : v){
                PackType pv = e*std::numeric_limits<PackType>::max();
                h ^= std::hash<PackType>{}(pv) + 0x9e3779b9 + (h << 6) + (h >> 2);
            }
            return h;
        }
    };

    
    static constexpr size_t START = 32,
                            END = 126,
                            N = END-START + 1;
    std::array<std::pair<cell_hash_t, char>, N> characters{};
    std::unordered_map<std::array<float,6>, char, ArrayHasher> cache{};

    constexpr CharacterMap(const Font& font, bool inverse=false){
        cell_hash_t max_vec{0};
        for(size_t i=0;i<N;++i){
            char c = i+START;
            cell_hash_t vector = char_qualify(c, font, inverse);
            characters[i] = {vector, c};
            for(size_t j=0;j<vector.size();++j)
                max_vec[j] = std::max(max_vec[j], vector[j]);
        }

        // normalisation
        std::replace(max_vec.begin(), max_vec.end(), 0, 1); // to no divide by 0
        for(size_t i=0;i<N;++i)
            for(auto&& [elem, max_elem] : std::views::zip(characters[i].first, max_vec))
                elem /= max_elem;
    }

    char best_match(const cell_hash_t& pos){
        if(auto val = cache.find(pos); val!=cache.end())
            return val->second;

        char best_char = ' ';
        float best_dist = std::numeric_limits<float>::infinity();
        for(auto&& [vec, c] : characters ){
            float dist = arr_distance<float, CELL_HASH_W*CELL_HASH_H>(vec, pos);
            if(best_dist < dist)
                continue;

            best_dist = dist;
            best_char = c;
        }

        cache.insert({pos, best_char});
        return best_char;
    }
};
