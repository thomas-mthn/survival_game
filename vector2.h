#ifndef VECTOR2
#define VECTOR2

#include "math.h"

typedef union{
    struct{float x,y;};
    float a[2];
} Vector2;

static Vector2 vector2Add(Vector2 v,Vector2 a){
    return (Vector2){v.x + a.x,v.y + a.y};
}

static Vector2 vector2Sub(Vector2 v,Vector2 a){
    return (Vector2){v.x - a.x,v.y - a.y};
}

static Vector2 vector2Mul(Vector2 v,Vector2 a){
    return (Vector2){v.x * a.x,v.y * a.y};
}

static Vector2 vector2Div(Vector2 v,Vector2 a){
    return (Vector2){v.x / a.x,v.y / a.y};
}

static Vector2 vector2AddS(Vector2 v,float a){
    v.x += a;
    v.y += a;
    return v;
}

static Vector2 vector2SubS(Vector2 v,float a){
    v.x -= a;
    v.y -= a;
    return v;
}

static Vector2 vector2MulS(Vector2 v,float a){
    v.x = v.x * a;
    v.y = v.y * a;
    return v;
}

static Vector2 vector2DivS(Vector2 v,float a){
    v.x /= a;
    v.y /= a;
    return v;
}

static float vec2LengthSquare(Vector2 v){
    return v.x * v.x + v.y * v.y;
}

static float vector2Length(Vector2 v){
    return mathSqrt(v.x * v.x + v.y * v.y);
}

static float vector2Dot(Vector2 v1,Vector2 v2){
    return v1.x * v2.x + v1.y * v2.y;
}

static float vector2Distance(Vector2 v1,Vector2 v2){
    return vector2Length((Vector2){v1.x - v2.x,v1.y - v2.y});
}

static float vector2DistanceSquare(Vector2 v1,Vector2 v2){
    return vec2LengthSquare(vector2Sub(v1,v2));
}

static Vector2 vector2Normalize(Vector2 v){
    float l = mathInverseSqrt(v.x * v.x + v.y * v.y);
    v.x *= l;
    v.y *= l;
    return v;
}

static Vector2 vector2Direction(Vector2 v1,Vector2 v2){
    v2.x -= v1.x;
    v2.y -= v1.y;
    return vector2Normalize(v2);
}

static Vector2 vector2Rotate(Vector2 v,float theta){
	Vector2 r;
	r.x = v.x * mathCos(theta) - v.y * mathSin(theta);
	r.y = v.x * mathSin(theta) + v.y * mathCos(theta);
	return r;
}

static Vector2 vector2Rotate90(Vector2 v){
	Vector2 r;
	r.x = -v.y;
	r.y = v.x;
	return r;
}

#endif
