#pragma once
#include <algorithm>
#include <array>
#include <cmath>

constexpr std::size_t CELL_HASH_W = 2, CELL_HASH_H = 3;
typedef std::array<float,CELL_HASH_H*CELL_HASH_W> cell_hash_t;

void enchance_contrast(cell_hash_t& pos, std::size_t exp){
    float max_val = *std::max_element(pos.begin(), pos.end());
    if(std::fpclassify(max_val) == FP_ZERO)
        return;

    std::transform(pos.begin(), pos.end(), pos.begin(), [=](float v){
       return std::pow(v/max_val,exp)*max_val;
    });
}

void enchance_contrast_with_external(cell_hash_t& vec, const cell_hash_t& external_vec, size_t exp){
    for(size_t i=0;i<vec.size();++i){
       float max_val = std::max(vec[i], external_vec[i]);
        if(std::fpclassify(max_val) == FP_ZERO)
           continue;
       vec[i] = std::pow(vec[i]/max_val,exp)*max_val;
    }
}

template<typename T, size_t N>
T arr_distance(const std::array<T, N>& a, const std::array<T, N>& b){
    const T sum_of_squares = [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        return (((a[Is]-b[Is])*(a[Is]-b[Is]))+...);
    }(std::make_index_sequence<N>{});

    return std::sqrt(sum_of_squares);
}
