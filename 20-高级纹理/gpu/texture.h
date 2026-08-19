#pragma once
#include "../global/base.h"
#include "../math/math.h"

/*
 * Texture
 *
 * CPU 端模拟的 GPU 纹理对象：保存一张 RGBA 像素缓冲，记录纹理采样参数，
 * 并根据输入的 UV 坐标返回采样颜色，供片元着色器使用。
 * - setBufferData: 保存像素数据，等价于 OpenGL 的 texImage2D。
 * - setParameter:  设置滤波与 U/V 环绕方式，等价于 OpenGL 的 texParameter。
 * - getColor:      按当前参数完成 UV 环绕和滤波，返回归一化的 RGBA 颜色。
 */
class Texture {
public:
	Texture();
	~Texture();

	// 申请存储空间，默认都是rgba格式
	void setBufferData(const uint32_t& width, const uint32_t& height, void* data);

	// 纹理采样：根据 UV 坐标赶回一个像素对应的纹理颜色
	math::vec4f getColor(float u, float v);

	// 设置当前纹理对象的采样方法： mFilter, mWrapU, mWrapV
	void setParameter(const uint32_t& type, const uint32_t& value);

private:
	// 在采样前把超出 [0, 1] 的 UV 坐标换算回有效范围，并按照当前设置的环绕方式决定具体怎么换算。
	void checkWrap(float& n,const uint32_t& type);

private:
	// 纹理像素数据，按 RGBA 每像素 4 字节连续存储
	RGBA* mBuffer{ nullptr };
	// 纹理宽度（像素）
	uint32_t mWidth{ 0 };
	// 纹理高度（像素）
	uint32_t mHeight{ 0 };

	// 纹理滤波方式：TEXTURE_FILTER_NEAREST 或 TEXTURE_FILTER_LINEAR
	uint32_t mFilter{ TEXTURE_FILTER_NEAREST };
	// U 方向环绕方式：TEXTURE_WRAP_REPEAT 或 TEXTURE_WRAP_MIRROR
	uint32_t mWrapU{ TEXTURE_WRAP_REPEAT };
	// V 方向环绕方式：TEXTURE_WRAP_REPEAT 或 TEXTURE_WRAP_MIRROR
	uint32_t mWrapV{ TEXTURE_WRAP_REPEAT };
};

// 纹理滤波（Texture Filtering）决定的是：
// 当 UV 坐标落不到整数纹素位置时，从纹理里取什么颜色。
// 纹理只是一张离散的像素图，而 UV 是连续浮点数，采样点通常会落在两个或多个纹素之间，滤波方式就是解决“怎么由周围的纹素推算出这个点的颜色”。   
//
//   - 最近邻滤波 TEXTURE_FILTER_NEAREST：直接用 round 找到离采样点最近的纹素，取它的颜色。速度快，但放大纹理会看到明显的方块锯齿。
//   - 双线性滤波 TEXTURE_FILTER_LINEAR：取采样点周围的 4 个纹素，先在垂直方向、再在水平方向做线性插值。颜色过渡平滑，放大时更柔和，但会稍微模糊细节。
//


// 方向环绕方式（Wrap Mode）规定的是：
// 当 UV 坐标超出常规的 [0, 1] 范围时，纹理该如何“延续”。
// 正常采样时 UV 在 0 到 1 之间对应整张纹理，但实际使用中 UV 经常超过这个区间，比如平铺地面、重复花纹时把 UV 设成 0~3，这时就需要用环绕方式决定如何映射。
//
//   - 重复环绕 TEXTURE_WRAP_REPEAT：把超出部分取小数，让纹理周期性地重复平铺。比如 UV 为 1.2，就等价于采样 0.2 位置，纹理会一张接一张铺开。
//   - 镜像环绕 TEXTURE_WRAP_MIRROR：每块纹理翻转方向交替排列，像照镜子一样。比如 UV 为 1.2 时映射到 0.8，边缘纹理连续对称，适合花纹或避免接缝突兀。


