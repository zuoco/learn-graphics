#include "lightShader.h"


LightShader::LightShader() {}
LightShader::~LightShader() {}

VsOutput LightShader::vertexShader(
	const std::map<uint32_t, BindingDescription>& bindingMap,
	const std::map<uint32_t, BufferObject*>& bufferMap,
	const uint32_t& index
) {
	VsOutput output;

	// 取出 Attribute 数值
	math::vec4f position = getVector(bindingMap, bufferMap, 0, index);

	//变化为齐次坐标
	position.w = 1.0f;

	math::vec3f normal = getVector(bindingMap, bufferMap, 1, index);

	math::vec2f uv = getVector(bindingMap, bufferMap, 2, index);

	output.mPosition = mProjectionMatrix * mViewMatrix * mModelMatrix * position;

	// 把法线从模型局部空间变换到世界空间.
	// 片元着色器里光照用的光方向是定义在世界空间的，如果法线还留在局部空间，两者坐标系不一致，dot 结果就没有意义.
	// 数学上严格的做法是乘模型矩阵的逆转置矩阵 (M⁻¹)ᵀ，因为法线本质上是“余向量”。这个项目直接乘 mModelMatrix，对纯旋转、平移、均匀缩放是正确的；
	// 如果模型被非均匀拉伸，法线方向会略微失真，这是当前实现的一个简化.
	output.mNormal = mModelMatrix * math::vec4f(normal, 0.0f);


	output.mUV = uv;

	return output;
}

void LightShader::fragmentShader(const VsOutput& input, FsOutput& output, const std::map<uint32_t, Texture*>& textures)
{

	output.mPixelPos.x = static_cast<int>(input.mPosition.x);
	output.mPixelPos.y = static_cast<int>(input.mPosition.y);
	output.mDepth = input.mPosition.z;

	// 取出法线
	auto normal = math::normalize(input.mNormal);
	auto lightDirection = math::normalize(mDirectionalLight.direction);

	// 取出 texture
	auto iter = textures.find(mDiffuseTexture);
	Texture* texture = nullptr;
	if (iter != textures.end()) {
		texture = iter->second;
	}

	// 计算颜色
	math::vec4f texColor = {1.0f, 1.0f, 1.0f, 1.0f};
	if (texture) {
		texColor = texture->getColor(input.mUV.x, input.mUV.y);
	}

	//
	// 计算漫反射光
	//
	// 定义一个存放漫反射结果的四维向量。默认构造会把 x/y/z/w 全部清零，不过下一行就会整体赋值，所以这里的初始值只是习惯性写法.
	math::vec4f  diffuseColor;

	//
	// 计算入射角余弦.
	//
	// lightDirection 是光线的入射方向, 所以 -lightDirection 才是指向光源的方向，
	// 与法线点积得到入射角的余弦值，负值（背光面）被截断成 0。
	// diff 就是光照系数
	float diff = math::dot(normal, -lightDirection);

	// 把结果限制在 [0, 1]。
	// 背光面的 cosθ 是负数，如果不处理，它会“减去”光，产生物理上不存在的负光。
	// clamp 之后等价于公式里的 max(cosθ, 0)：背光面直接得到 0，也就是没有漫反射光。
	diff = std::clamp(diff, 0.0f, 1.0f);  // 把一个值限制在指定的最小值和最大值范围内

	// texColor * diff 是向量×标量，把纹理色每个通道都乘上光照系数 diff.
	// 再乘 math::vec4f(color, 1) 是向量×向量的逐分量相乘，用光源的 RGB 分别调制三个颜色通道，
	// alpha 则保持为texColor.a × 1 × 1.
	diffuseColor = texColor * diff * math::vec4f(mDirectionalLight.color, 1.0f);

	//
	// 计算环境光
	//
	math::vec4f  envColor;
	envColor = texColor * math::vec4f(mEnvLight, 1.0f);

	//
	output.mColor = vectorToRGBA(diffuseColor + envColor);
}
