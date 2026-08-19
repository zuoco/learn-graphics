#pragma once
#include "../global/base.h"
#include "dataStructures.h"
#include "bufferObject.h"

/*
* class Shader：
* 着色器抽象基类，模拟 OpenGL 的可编程着色器管线。
* 子类需实现 vertexShader（顶点着色）和 fragmentShader（片元着色）两个纯虚函数。
*
* 管线流程：
*   Vertex Shader → 透视除法 → 屏幕映射 → 光栅化 → Fragment Shader
*
* 使用方式：
*   1. 继承 Shader 实现自定义 vertexShader / fragmentShader
*   2. 调用 getVector() 从 VBO 中读取顶点属性
*   3. 调用 vectorToRGBA() 将 vec4f 颜色转为 0-255 的 RGBA
*   4. 通过 GPU::useProgram() 绑定到渲染管线
*/
class Shader {
public:
	Shader() {}
	~Shader() {}
	virtual VsOutput vertexShader(
		const std::map<uint32_t, BindingDescription>& bindingMap,
		const std::map<uint32_t,BufferObject*>& bufferMap,

		const uint32_t& index
	) = 0;

	virtual void fragmentShader(const VsOutput& input, FsOutput& output) = 0;

public:
	
	math::vec4f getVector(
		const std::map<uint32_t, BindingDescription>& bindingMap,
		const std::map<uint32_t, BufferObject*>& bufferMap,
		const uint32_t& attributeLocation,
		const uint32_t& index);

	RGBA vectorToRGBA(const math::vec4f& v) {
		RGBA color;
		color.mR = v.x * 255.0;
		color.mG = v.y * 255.0;
		color.mB = v.z * 255.0;
		color.mA = v.w * 255.0;

		return color;
	}
};
