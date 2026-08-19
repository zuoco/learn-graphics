#pragma once
#include "../shader.h"
#include "../../math/math.h"

struct DirectionalLight {
	math::vec3f color;      // 光源的 RGB 颜色兼强度，用 0.0–1.0 浮点表示。它直接作为乘数参与光照，(1,1,1) 就是全强度白光。
	math::vec3f direction;  // 光线的行进方向，即从光源指向场景的方向向量。这里有个容易搞错的符号约定：它不是“从物体指向光源”的向量。
};

class LightShader :public Shader {
public:
	LightShader();
	~LightShader();

	// 顶点着色器: 只处理顶点
	VsOutput vertexShader(
		const std::map<uint32_t, BindingDescription>& bindingMap,
		const std::map<uint32_t, BufferObject*>& bufferMap,
		const uint32_t& index
	) override;

	// 片元着色: 逐像素着色
	void fragmentShader(const VsOutput& input, FsOutput& output, const std::map<uint32_t, Texture*>& textures)override;

public:
	// uniforms
	math::mat4f mModelMatrix;
	math::mat4f mViewMatrix;
	math::mat4f mProjectionMatrix;

	uint32_t mDiffuseTexture{ 0 };        // 纹理 ID

	//
	// 光源参数 
    //
	
	// 方向光（平行光）:  
	// 携带 color 和 direction 两个字段，在片元着色器里做漫反射计算：用 dot(法线, -光方向) 判断这个面朝向光源的程度，再乘纹理色和光源色。
	// 结果是依赖法线方向的——正对光源的面亮，侧着的面暗，背光面为 0。它让立方体有了立体感和明暗对比。
	DirectionalLight mDirectionalLight;

	// 环境光: 
	// 只有一个 vec3f（颜色兼强度），直接 纹理色 × 环境光，与法线、视角、光源方向都无关。它模拟的是场景中多次反弹后的间接光，给所有像素一个统一的亮度下限。
	// 没有它，背光面会死黑一片；有它，暗部至少能看到纹理和轮廓。
	math::vec3f mEnvLight;
}; 