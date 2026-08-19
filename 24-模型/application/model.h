#pragma once
#include "../global/base.h"
#include "../math/math.h"
#include "image.h"
#include "../gpu/shader/lightShader.h"

#include "assimp/Importer.hpp"
#include "assimp/scene.h"
#include "assimp/postprocess.h"

//
// 一个顶点的完整属性包 —— GPU 渲染管线中最小的"每点数据"单元.   
// 对应 OpenGL/WebGPU 里常说的 "vertex attribute" 集合.   
// 三个字段分别服务于三个不同的渲染阶段. 
//
struct Vertex {
    math::vec3f position;   // 位置：3×float = 12B
    math::vec3f normal;     // 法线：3×float = 12B
    math::vec2f texCoords;  // 纹理坐标：2×float = 8B
};  // 总计 32 字节，紧凑交错布局


class Model;


//
// 一个 Mesh 对象 = 场景图中的一个节点.    
// Mesh 是"场景图节点 + 几何单元"的合并体.  
// 
class Mesh {
public:
	Mesh(
		const std::vector<Vertex>& vertices, 
		const std::vector<unsigned int> indices, 
		uint32_t diffuseTexture,
		const math::mat4f& localMatrix
	);

	~Mesh();

	void addChild(Mesh* mesh);

	// 这是整个场景树的渲染引擎, 前序遍历 Mesh 树：先画自己，再画子节点；矩阵沿树累乘，几何体逐节点独立绘制.  
	// preMatrix: 祖先链累积下来的矩阵——从根（含模型矩阵 M）到父节点一路乘下来的结果，每个调用者把它当作"我已经算到这一步，孩子接着乘". 
	// 名字叫 pre（前缀）而不是 parent，因为它不只是直接父节点，而是全部祖先的累积.  
	// 整棵树的起点是 Model::draw 里的单位矩阵.   
	void draw(const math::mat4f& preMatrix, LightShader* shader);

private:
	// Model 可以读写 Mesh 的私有成员（mVao/mVbo/mEbo/mTexture/mIndicesCount/mLocalMatrix/mChildren），就像访问自己的成员一样.   
	// 声明位置（private 区）不影响权限 —— friend 对声明前后所有私有成员都生效，放 private 区只是表达 " Model 是我的私交，不是公开 API " 的语义.   
	friend class Model;

	// 软件渲染器里的资源 ID
	uint32_t mVao{ 0 };
	uint32_t mVbo{ 0 };
	uint32_t mEbo{ 0 };
	// 漫反射纹理 ID
	uint32_t mTexture{ 0 };

	// 索引数量
	// 注意与顶点数不是一个概念, 顶点被索引复用, 一个模型文件里顶点数 7036（霸王龙 glb 的实际值）.  
	// 但三角形可能有上万个——每个三角形由 3 个索引引用，相邻三角形共享同一批顶点，所以索引数 ≈ 三角形数 × 3，远大于顶点数.  
	// VBO 里只存一份去重后的顶点，EBO 里的索引按需引用它们. 
	uint32_t mIndicesCount{ 0 };

	// Mesh 在场景树中的"局部变换矩阵" —— 描述这个节点相对于其父节点坐标系的位置/旋转/缩放（区别于整棵树的"世界矩阵"）.  
	// 这是场景图（scene graph）的标准概念：世界矩阵 = 父世界矩阵 × 自身局部矩阵.  
	math::mat4f mLocalMatrix;

	std::vector<Mesh*> mChildren;  // 直接子节点列表（任意数量，多叉树）
};


//
// Model 是整个模型系统的门面（Facade）——加载器、场景树所有者、渲染入口三者合一.  
// main.cpp 只跟 Model 打交道，完全不碰 Mesh 树内部。用户视角的用法就三行：
//     
//   model = new Model();
//   model->read(modelPath);       // 加载文件（main.cpp:82）
//   model->setModelMatrix(m);     // 每帧设模型矩阵（main.cpp:51）
//   model->draw(shader);          // 每帧渲染（main.cpp:65）
//   delete model;                 // 析构统一释放
//
class Model {
public:
	Model();

	// Mesh::~Mesh 只释放自己的 GPU 句柄、不递归删子节点（model.cpp:35-46）,  
	// 所以 Model 需要一个不依赖树结构的集中释放手段 —— 扁平列表就是答案：不递归、不查树，顺序 delete 即可.  
	~Model();

	// 把磁盘上的模型文件变成一棵可以渲染的 Mesh 场景树
	bool read(const std::string& path);

	// 
	void draw(LightShader* shader);

	void setModelMatrix(const math::mat4f& m);

private:
	//
	// 把 assimp 的 aiNode 树逐层复制成本项目的 Mesh 树, 一个纯递归的深度优先遍历.   
	//
	// 三个参数就是递归的"上下文"：
	// - parent —— 转换结果挂到哪个节点下（本项目树的父节点）；
	// - ainode —— 当前正在转换的 assimp 节点（源树的节点）；
	// - scene —— 全局场景，里面是共享的网格数组和材质，所有节点转换都要靠它。
	//
	// 递归调用的模式是"先转换自己，再转换子节点"（前序遍历）
	void processNode(Mesh* parent, aiNode* ainode, const aiScene* scene);
	
	// 将 assimp 的单个 aiMesh 转换为渲染器可用的 Mesh 对象
	Mesh* processMesh(aiMesh* aimesh, const aiScene* scene);

	// 从材质中提取指定类型的纹理路径，加载图片并上传到渲染器. 
	// 返回值是 OpenGL 纹理对象的 ID，也叫纹理句柄, 这个 ID 最终存入 Mesh 的 mDiffuseTexture 成员，draw() 时绑定它，片元着色器采样决定每个像素的颜色.   
	uint32_t processTexture(
		const aiMaterial* material,
		const aiTextureType& type,	
		const aiScene* scene
	);

	// 将 Image* 中的像素数据上传到渲染器，创建一个可用的纹理对象, 返回纹理ID, 
	// 这个 ID 就是后续 sgl->bindTexture(id) 时的句柄，绘制时绑定它，片元着色器才能采样这张纹理. 
	uint32_t createTexture(Image* image);

	static math::mat4f getMat4f(aiMatrix4x4 value);

private:
    // 模型文件所在的目录
	std::string mRootPath{};

	// 整棵场景树的根节点指针 —— 所有渲染遍历的起点、模型矩阵的锚点、加载状态的标志。
	Mesh* mRootMesh{ nullptr };

	// 
	// 所有"有几何"的 mesh 的扁平指针列表 —— Model 对它们的所有权所在.   
	// 只有 processMesh 返回的几何 mesh 进 mMeshes——无几何的中间节点（aiNode 对应）和 mRootMesh 都不进。
	// 所以列表里装的是"这个模型里所有真正可绘制的东西"
	//
	// mMeshes = 所有可绘制 mesh 的扁平所有权列表 —— processNode 时收"几何 mesh", 
	// 析构时统一 delete；它是"树管渲染、列表管释放"双结构设计中的所有权半边.  
	std::vector<Mesh*> mMeshes;

	// 
	// image path and textureID
    // 真实模型的多个 mesh 经常共享同一张贴图（比如一个身体贴图被几十个网格引用）.   
	// 没有缓存的话每个 mesh 都会重新解码、重新上传一份——浪费显存和加载时间.   
	// 有了缓存，同一张图只上传一次，后面的 mesh 拿到同一个 ID（这也解释了为什么 Mesh::mTexture 只持 ID、不负责释放——多 mesh 共享一个ID，谁也不能单独释放）.   
	std::map<std::string, uint32_t> mTextureCache;
};
