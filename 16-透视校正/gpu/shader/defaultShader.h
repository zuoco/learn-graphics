#pragma once
#include "../shader.h"
#include "../../math/math.h"

class DefaultShader:public Shader {
public:
	DefaultShader();
	~DefaultShader();

	VsOutput vertexShader(
		const std::map<uint32_t, BindingDescription>& bindingMap,  // VAO
		const std::map<uint32_t, BufferObject*>& bufferMap,        // VBO
		const uint32_t& index  // 顶点索引
	)override;

	void fragmentShader(const VsOutput& input, FsOutput& output)override;

public:

	math::mat4f mModelMatrix;      // 不影响顶点向量的 w 分量，且w不影响顶点向量其他分量
	math::mat4f mViewMatrix;       // 不影响顶点向量的 w 分量，但w影响顶点向量中的z分量
	math::mat4f mProjectionMatrix; // 会影响顶点向量的 w 分量(将w置为-z)，且w影响顶点向量中的z分量

	// ========================= 关于 z 和 w 的关系 ================================
	// 1. 顶点离相机越远，`|z_view|` 越大，`w` 越大，除以 w 后缩得越小——这就是"近大远小"的数学来源。
	//    若 w 恒为 1（如用 `ortho` 矩阵），这一步变成除以 1，投影退化为正交投影。
	// 2. 裁剪在透视除法之前做，如果先除 w 再裁剪，`w ≤ 0` 的顶点（在相机身后/相机平面上）会因除以负数或零而翻转、爆掉。
	//    所以 w 存在就是为了让裁剪能在除法前安全进行。
	// 3. 屏幕空间线性插值假设"屏幕上均匀走一步，属性均匀变一点"，
	//    但透视投影下这是错的： 靠近相机的部分在屏幕上被拉伸，属性变化应该更快。
	//    数学上的关键事实： 属性对 1/w 才是线性的：
	//       --------------------------------------------------------
	//       |1. perspectiveDivision:  属性 ×= 1/w          ← 先乘    |
	//       |2. 光栅化:                对 1/w、属性做线性插值           |
	//       |3. perspectiveRecover:   属性 ÷= 1/w          ← 再除回   |
	//       ---------------------------------------------------------
	//    如果所有顶点 w 相同（1/w 常数），乘除相消，透视校正自动退化为普通插值且正确；
	//    只有当顶点 w 各异时，校正才有实际效果， 这正是本课要处理的场景。
	// =====================================================================================
	//
	// w 是深度信息在齐次坐标里的化身，它制造了近大远小（除法）、撑起了裁剪（判据）、
	// 也迫使我们引入 1/w 插值（透视校正），三个机制环环相扣。
	//
	// w = 0 意味着顶点在相机平面上（z_view = 0），此时 1/w 无穷大、除法炸掉。
	// 所以裁剪器的第一个平面就是 w > 0， 把这类顶点先剔除，管线才安全。
};
