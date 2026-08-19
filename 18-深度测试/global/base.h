#pragma once

#include<iostream>
#include<vector>
#include<map>
#include<cmath>
#include<cstring>
#include<cstdint>
#include<assert.h>

#define PI					3.14159265358979323
#define DEG2RAD(theta)		(0.01745329251994329 * (theta))
#define FRACTION(v)			((v) - (int)(v))

using byte = unsigned char;

struct RGBA {
	byte mR;
	byte mG;
	byte mB;
	byte mA;

	RGBA(
		byte r = 255,
		byte g = 255,
		byte b = 255,
		byte a = 255)
	{
		mR = r;
		mG = g;
		mB = b;
		mA = a;
	}
};

#define ARRAY_BUFFER 0
#define ELEMENT_ARRAY_BUFFER 1

#define DRAW_LINES 0
#define DRAW_TRIANGLES 1

#define CULL_FACE 1       // 背面剔除开关
#define FRONT_FACE 0      // 剔除"正面"
#define BACK_FACE 1       // 剔除"背面"
#define FRONT_FACE_CW 0   // 顺时针（CW）算正面
#define FRONT_FACE_CCW 1  // 逆时针（CCW）算正面


#define DEPTH_TEST 2      // 深度测试开关
#define DEPTH_LESS 0      // 新片段深度 < 缓冲中旧深度 才算通
#define DEPTH_GREATER 1   // 新片段深度 > 缓冲中旧深度 才算通
