#pragma once
#include <cmath>
#include <raylib.h>

char character_from_lightness(float lightness){
  constexpr char CHARS[] = {' ', '.', ':', '-', '=', '+', '*', '#', '%', '@'};
  const int index = std::floor(lightness * (sizeof(CHARS)-1));
  return CHARS[index];
}

float rgba_to_luminance(float r, float g, float b, float a){
  return (0.2126f*r + 0.7152f*g + 0.0722f*b)*a/255/255;
}
float rgba_to_luminance(Color c){return rgba_to_luminance(c.r, c.g, c.b, c.a);}

