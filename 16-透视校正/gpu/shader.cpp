#include "shader.h"

// 从 VBO 中读取第 index 个顶点的属性数据（attributeLocation 指定的属性）
// 参数：
//   bindingMap       —— VAO 的属性绑定表（attributeLocation → BindingDescription）
//   bufferMap        —— 所有 VBO 的 id → BufferObject 映射表
//   attributeLocation —— 属性位置（0 = 位置，1 = 颜色，2 = UV）
//   index            —— 顶点索引（来自 EBO）
// 返回：该顶点的属性值（vec4f；未用到的分量保持未初始化，如位置只有 xyz）
math::vec4f Shader::getVector(
	const std::map<uint32_t, BindingDescription>& bindingMap, // VAO 集合
	const std::map<uint32_t, BufferObject*>& bufferMap,       // VBO 集合
	const uint32_t& attributeLocation,                        // 属性位置, 需要那个 VBO
	const uint32_t& index                                     // 顶点索引
)
{
	// 1. 读取指定 VBO ( attributeLocation ) 对应的 VAO
	auto bindingIter = bindingMap.find(attributeLocation);
	if (bindingIter == bindingMap.end()) {
		assert(false);
	}
	auto bindingDescription = bindingIter->second;

	// 2. 按 mVboId 从 bufferMap 中取出对应的 BufferObject（一个VBO对象）
	auto vboID = bindingDescription.mVboId;
	auto vboIter = bufferMap.find(vboID);
	if (vboIter == bufferMap.end()) {
		assert(false);
	}
	BufferObject* vbo = vboIter->second;

	// 3. 从 vbo 中读取数据
	uint32_t dataOffset = bindingDescription.mStride * index + bindingDescription.mOffset; // 计算第 index 个顶点的属性的起始字节地址偏移
	uint32_t dataSize = bindingDescription.mItemSize * sizeof(float); // 该属性每个顶点占的字节数：itemSize × sizeof(float)
	const byte* buffer = vbo->getBuffer() + dataOffset;               // 起始地址

	// 4. 把当点顶点的当前属性读取到result中
	// 有的属性没有4个分量，只有3个或2个分量
	math::vec4f result;                 // 默认值 x = y = z = w = 0;
	memcpy(&result, buffer, dataSize);  // 从 buffer 拷贝 dataSize 字节到 result

	return result;
}
