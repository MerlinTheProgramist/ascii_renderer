#include <cassert>
#include <raylib-cpp.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include <raylib.h>
#include <array>
#include <unordered_map>
#include <utility>
#include <iostream>

struct SubImage{
    Image& im;
    raylib::Vector2 pos;
    raylib::Vector2 size;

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
    Color GetColor(int x, int y){
        return GetImageColor(im, pos.x+x, pos.y+y);
    }
};

float radius(float k,size_t n,float b){
    if(k>n-b)
        return 1; // put on the boundary
    else
        return std::sqrtf((k-1.0f/2)/(n-(b+1)/2)); // apply square root
}

template<size_t N, float alpha=1.0f>
std::array<raylib::Vector2, N> sunflower(float rad){
    std::array<raylib::Vector2, N> ps{};
    float b = std::round(alpha*std::sqrtf(static_cast<float>(N))); // number of boundary points
    float phi = (std::sqrtf(5)+1)/2;                               // golden ratio
    for(size_t k=0;k<N;++k){
        float r = rad*radius(k,N,b);
        float theta = 2*PI*k/std::pow(phi, 2);
        ps[k] = Vector2{r*std::cos(theta), r*std::sin(theta)};
    }
    return ps;
}

float rgba_to_luminance(float r, float g, float b, float a){
  return (0.2126f*r + 0.7152f*g + 0.0722f*b)*a/255/255;
}
float rgba_to_luminance(Color c){return rgba_to_luminance(c.r, c.g, c.b, c.a);}

constexpr size_t CELL_HASH_W = 2, CELL_HASH_H = 3;
typedef std::array<float,CELL_HASH_H*CELL_HASH_W> cell_hash_t;

void enchance_contrast(cell_hash_t& pos, size_t exp){
    float max_val = *std::max_element(pos.begin(), pos.end());
    if((int)max_val == 0)
        return;

    std::transform(pos.begin(), pos.end(), pos.begin(), [=](float v){
       return std::pow(v/max_val,exp)*max_val;
    });
}

template <std::size_t N, class F>
constexpr auto array_from_fn(F&& f) {
    using T = decltype(f(std::size_t{}));

    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        return std::array<T, N>{f(Is)...};
    }(std::make_index_sequence<N>{});
}

template<typename T, size_t N>
T pos_distance(const std::array<T, N>& a, const std::array<T, N>& b){
    const T sum_of_squares = [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        return (std::pow(a[Is]-b[Is], 2)+...);
    }(std::make_index_sequence<N>{});

    return std::sqrt(sum_of_squares);
}

template<size_t N>
cell_hash_t im_qualify(SubImage im){

    constexpr float OFFSET = 0.15;
    const float RAD = 0.85*im.size.x/3;

    std::array<raylib::Vector2, N> samples_pattern = (N<=4)
        ? array_from_fn<N>([&](size_t i){return raylib::Vector2{std::sin(i*2*PI/N), std::cos(i*2*PI/N)}*RAD*4/9;})
        : sunflower<N>(RAD);


    cell_hash_t pos{0};

    for(size_t i=0;i<CELL_HASH_W;++i){
        float x = RAD + (im.size.x - 2*RAD) * i;
        for(size_t j=0;j<CELL_HASH_H;++j){
            float y = RAD + j*(float)(im.size.y-(2-OFFSET)*RAD)/2 - i*RAD*OFFSET;

            size_t sample_n = 0;
            for(raylib::Vector2 sample : samples_pattern){
                sample += {(float)x, (float)y};
                sample = raylib::Vector2{std::floor(sample.x), std::floor(sample.y)};

                if(0 > sample.x || sample.x >= im.size.x || 0 > sample.y || sample.y >= im.size.y)
                    continue;

                pos[i*CELL_HASH_H + j] += rgba_to_luminance(im.GetColor(sample.x, sample.y));
                sample_n += 1;
            }
            if(sample_n > 0)
                pos[i*CELL_HASH_H + j] /= sample_n;

            #ifdef DEBUG
                DrawCircleLines(x,y,RAD, PINK);
                DrawCircle(x,y,RAD,{(uint8_t)(255*pos[i*CELL_HASH_H+j]), (uint8_t)(255*pos[i*CELL_HASH_H+j]), (uint8_t)(255*pos[i*CELL_HASH_H+j]), 255});
                for(raylib::Vector2 sample : samples_pattern){
                    sample += {x, y};
                    if(0.0f > sample.x || sample.x >= im.size.x || 0.0f > sample.y || sample.y >= im.size.y)
                        continue;
                    DrawPixel(sample.x,sample.y, im.GetColor(sample.x, sample.y));
                }
            #endif
        }
    }        
    return pos;
}

cell_hash_t char_qualify(char c){
    constexpr int PT = 10;

    #ifdef DEBUG
        BeginDrawing();
    #endif
        
    Font font = LoadFont("FreeMono.otf");
    char str[2] = {c, 0};


    Image letter = ImageTextEx(font, str, font.baseSize*PT, 0, WHITE);

    auto pos = im_qualify<500>(SubImage(letter));

    enchance_contrast(pos, 2);

    #ifdef DEBUG
        int h = letter.height, w = letter.width;
        Texture2D tex = LoadTextureFromImage(letter);
            ClearBackground(DARKGRAY);
            DrawRectangleLines(0,0,w,h,BLUE);
            DrawText(TextFormat("h=%i,w=%i", h, w), 10, 10, 10, RED);
        EndDrawing();

        printf("%c = {", c);
        std::ranges::copy(pos, std::ostream_iterator<float>{std::cout, ", "});
        printf("}\n");
        // getchar();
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

    constexpr CharacterMap(){
        for(size_t i=0;i<N;++i){
            char c = i+START;
            auto vec = char_qualify(c);
            characters[i] = {vec, c};
        }
    }

    char best_match(const cell_hash_t& pos){
        if(auto val = cache.find(pos); val!=cache.end())
            return val->second;

        char best_char = ' ';
        float best_dist = std::numeric_limits<float>::infinity();
        for(auto&& [vec, c] : characters ){
            float dist = pos_distance(vec, pos);
            if(best_dist < dist)
                continue;

            best_dist = dist;
            best_char = c;
        }

        cache.insert({pos, best_char});
        return best_char;
    }
};
