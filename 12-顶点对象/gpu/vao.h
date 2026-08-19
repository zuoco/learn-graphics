#pragma once
#include "../global/base.h"
#include "dataStructures.h"

// VAO (Vertex Array Object) —— 顶点数组对象
// 存储顶点属性的布局描述，通过 mBindingMap 管理多个 binding point：
//   key: binding index（属性索引，如 0=position, 1=color, 2=UV）
//   value: BindingDescription（描述如何从 VBO 中读取该属性）
//
// 设计参考 OpenGL 4.x 的 Vertex Attrib Binding 模型，支持：
//   - 交错布局（interleaved）：多个属性共享同一 VBO，通过 stride/offset 区分
//   - 分离布局（separate）：每个属性使用独立 VBO
class VertexArrayObject {
public:

	VertexArrayObject();
	~VertexArrayObject();

	void set(uint32_t binding, uint32_t vboId, size_t itemSize, size_t stride, size_t offset);

	std::map<uint32_t, BindingDescription> getBindingMap() const;

private:
	std::map<uint32_t, BindingDescription> mBindingMap;
};