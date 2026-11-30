
#include <cmath>
#include <limits>
#include <numbers>

constexpr double pi = std::numbers::pi;

constexpr float csin(float x){
  while(x>pi)
    x -= 2.0f * pi;
  while(x<-pi)
    x += 2.0f * pi;

  float term = x, sum = x;

  for(int n=1;n<10;++n){
    term *= -x*x/(2*n*(2*n+1));
    sum += term;
  }
  return sum;
}

static_assert(std::fpclassify(csin(0.0f)) == FP_ZERO);

constexpr float ccos(float x){
  return csin(x + pi / 2.0f);
}

constexpr float cpowfu(float x, std::size_t e){
    float res = 1;
    for(;e>0;--e)
        res *= x;
    return res;
}

constexpr float csqrtf(float x) {
    if(x < 0.f)
        throw "negative argument";
    if(std::fpclassify(x) == FP_ZERO)
        return 0.f;

    float guess = x;
    for(int i=0;i<20; ++i)
        guess = (guess + x/guess) / 2;
    return guess;
}

constexpr float croundf(float x) {
    if(x>=0.f)
        return static_cast<float>(static_cast<long long>(x + 0.5f));
    else
        return static_cast<float>(static_cast<long long>(x - 0.5f));
}
