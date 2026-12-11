#ifndef MATH_H
#define MATH_H

#ifdef __TINYC__
#include <math.h>
#endif

#include "langext.h"

#ifdef _MSC_VER
#include <intrin.h>
#elif defined(__GNUC__)
#include <immintrin.h>
#endif

#define MATH_EPSILON 0.0001f

static int mathAbsi(int v){
    return v < 0 ? -v : v;
}

static float mathAbsf(float v){
    return v < 0 ? -v : v;
}

static int mathMax(int v1,int v2){
    return v1 > v2 ? v1 : v2;
}

static int mathMaxi(int v1,int v2){
    return v1 > v2 ? v1 : v2;
}

static int mathMini(int v1,int v2){
    return v1 < v2 ? v1 : v2;
}

static float mathMaxf(float v1,float v2){
    return v1 > v2 ? v1 : v2;
}

static float mathMinf(float v1,float v2){
    return v1 < v2 ? v1 : v2;
}

#define mathAbs(X)   generic((X),float: mathAbsf,default: mathAbsi)(X)
#define mathMax(X,Y) generic((X),float: mathMaxf,default: mathMaxi)(X,Y)
#define mathMin(X,Y) generic((X),float: mathMinf,default: mathMini)(X,Y)

static float mathClamp(float v,float max,float min){
    return mathMin(mathMax(v,max),min);
}

static float mathFloor(float value){
#ifdef __TINYC__
    return floorf(value);
#else
    __m128 v = _mm_set_ss(value);
    return _mm_cvtss_f32(_mm_floor_ss(v,v));
#endif
}

static float mathFract(float v){
    return v - mathFloor(v);
}

static float mathMix(float v1,float v2,float mix){
    return v1 + (v2 - v1)  * mix;
}

static unsigned mathHash(unsigned x){
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
	return x;
}

static unsigned mathRandom(void){
    static unsigned v = 2463534242u;
    v = mathHash(v);
    return v;
}

static float mathReciprocal(float value){
#ifdef __TINYC__
    return 1 / value;
#else
    return _mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(value)));
#endif
}

static float mathSqrt(float value){
#ifdef __TINYC__
    return sqrtf(value);
#else
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value)));
#endif
}

static float mathInverseSqrt(float value){
#ifdef __TINYC__
    return 1.0f / sqrtf(value);
#else
    return _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(value)));
#endif
}

float mathCos(float value);

static float mathSin(float value){
    return mathCos(value - (1 / 4.0f));
}

#endif
