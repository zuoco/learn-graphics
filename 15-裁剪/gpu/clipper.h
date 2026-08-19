#pragma once
#include "dataStructures.h"

/**
 * @brief 裁剪器类，实现 Sutherland-Hodgman 视锥体裁剪算法
 *
 * 在齐次裁剪空间中对 7 个裁剪平面进行裁剪：
 * - 视锥体 6 个平面：近平面、远平面、左平面、右平面、上平面、下平面
 * - 额外 1 个检查：w > 0（剔除相机后方顶点）
 *
 * @note w > 0 平面不是视锥体平面，而是齐次坐标的合法性检查。
 *       在透视除法前，必须确保顶点在相机前方（w > 0），这样剔除相机后方顶点。
 */
class Clipper {
public:
	/**
	 * @brief 裁剪入口函数，根据图元类型执行裁剪操作
	 *
	 * 实现 Sutherland-Hodgman 裁剪算法的核心逻辑，对单个多边形依次用 7 个裁剪平面进行裁剪。
	 * 通过 outputs 参数返回裁剪后的顶点列表。对于三角形，裁剪后可能是 3~6 个顶点的凸多边形。
	 *
	 * @param drawMode  图元类型，DRAW_TRIANGLES（三角形）或 DRAW_LINES（线段）
	 * @param primitives 输入的顶点数据列表
	 * @param outputs   裁剪后的顶点数据列表（输出参数）
	 */
	static void doClipSpace(const uint32_t& drawMode, const std::vector<VsOutput>& primitives, std::vector<VsOutput>& outputs);

private:
	/**
	 * @brief Sutherland-Hodgman 裁剪算法的核心实现
	 *
	 * 对单个多边形（三角形或线段）依次用 7 个裁剪平面进行裁剪。
	 * 算法流程：对每个裁剪平面，遍历多边形的每条边，判断顶点是否在内侧，
	 * 根据情况输出交点或保留顶点，最终得到裁剪后的多边形。
	 *
	 * @param drawMode  图元类型，DRAW_TRIANGLES（三角形）或 DRAW_LINES（线段）
	 * @param primitive 输入的多边形顶点列表（三角形为3个顶点，线段为2个顶点）
	 * @param outputs   裁剪后的顶点列表（输出参数，调用前必须为空）
	 */
	static void sutherlandHodgman(const uint32_t& drawMode, const std::vector<VsOutput>& primitive, std::vector<VsOutput>& outputs);

	/**
	 * @brief 判断一个点是否在裁剪平面的内侧（可见区域）
	 *
	 * 通过计算点到平面的有符号距离来判断位置：
	 * - dot(point, plane) >= 0：点在平面内侧（可见），返回 true
	 * - dot(point, plane) < 0：点在平面外侧（不可见），返回 false
	 *
	 * @param point 齐次坐标点 (x, y, z, w)
	 * @param plane 裁剪平面方程 (a, b, c, d)，表示 ax + by + cz + dw = 0
	 * @return true  点在裁剪平面内侧，应该保留
	 * @return false 点在裁剪平面外侧，应该被裁剪
	 */
	static bool inside(const math::vec4f& point, const math::vec4f& plane);

	/**
	 * @brief 计算线段与裁剪平面的交点，并插值出交点处的顶点属性
	 *
	 * 使用有符号距离计算插值权重：weight = d1 / (d1 - d2)
	 * 然后对位置、颜色、UV 做线性插值，生成新的交点顶点。
	 *
	 * @param last    线段起点（VsOutput 结构体，包含位置、颜色、UV）
	 * @param current 线段终点（VsOutput 结构体，包含位置、颜色、UV）
	 * @param plane   裁剪平面方程
	 * @return VsOutput 插值后的交点，其位置、颜色、UV 均已线性插值
	 */
	static VsOutput intersect(const VsOutput& last, const VsOutput& current, const math::vec4f& plane);
};