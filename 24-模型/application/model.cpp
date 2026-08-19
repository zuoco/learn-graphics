#include "model.h"
#include "../gpu/gpu.h"

Mesh::Mesh(
	const std::vector<Vertex>& vertices,
	const std::vector<unsigned int> indices,
	uint32_t diffuseTexture,
	const math::mat4f& localMatrix) {
	//������Ϊһ���ڵ�
	mLocalMatrix = localMatrix;
	mTexture = diffuseTexture;

	if (vertices.empty() || indices.empty()) {
		return;
	}

	mVao = sgl->genVertexArray();
	mVbo = sgl->genBuffer();
	mEbo = sgl->genBuffer();

	sgl->bindBuffer(ARRAY_BUFFER, mVbo);
	sgl->bufferData(ARRAY_BUFFER, vertices.size() * sizeof(Vertex), (void*) & vertices[0]);

	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, mEbo);
	sgl->bufferData(ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), (void*)&indices[0]);
	mIndicesCount = indices.size();

	sgl->bindVertexArray(mVao);
	sgl->vertexAttributePointer(0, 3, sizeof(Vertex), 0);
	sgl->vertexAttributePointer(1, 3, sizeof(Vertex), sizeof(float) * 3);
	sgl->vertexAttributePointer(2, 2, sizeof(Vertex), sizeof(float) * 6);
	sgl->bindVertexArray(0);
}

Mesh::~Mesh() {
	if (mVao) {
		sgl->deleteVertexArray(mVao);
	}
	if (mVbo) {
		sgl->deleteBuffer(mVbo);
	}
	if (mEbo) {
		sgl->deleteBuffer(mEbo);
	}

}

void Mesh::addChild(Mesh* mesh) {
	mChildren.push_back(mesh);
}

void Mesh::draw(const math::mat4f& preMatrix, LightShader* shader) {

	// 矩阵累乘 — 父节点的世界矩阵 × 本节点的局部矩阵，得到本节点的世界矩阵。沿树向下传递，子节点在此基础上继续累乘
	auto modelMatrix = preMatrix * mLocalMatrix;

	// 有几何体才绘制 — mVao == 0 说明是空的中间节点（只有变换，没有顶点数据），跳过绘制但仍然向下递归
	if (mVao) {

		// 传模型矩阵给着色器 — 顶点着色器用它把模型空间坐标变换到世界空间
		shader->mModelMatrix = modelMatrix;

		// 绑定漫反射纹理 — mTexture != 0 时传给着色器, 片元着色器采样它决定像素颜色, 无纹理时跳过（着色器用默认颜色）
		if (mTexture) {
			shader->mDiffuseTexture = mTexture;
		}

		// 
		sgl->bindVertexArray(mVao);
		sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, mEbo);
		// 用索引绘制三角形
		sgl->drawElement(DRAW_TRIANGLES, 0, mIndicesCount);
		sgl->bindVertexArray(0);
	}

	for (auto mesh : mChildren) {
		// 递归子节点 — 把本节点的世界矩阵传下去，子节点在此基础上继续累乘自己的局部矩阵
		// 每递归一次就绘制一个 Mesh
		mesh->draw(modelMatrix, shader);
	}
}

Model::Model() {

}

Model::~Model() {
	
	// 逐个 delete, 触发各自析构释放 VAO/VBO/EBO
	for (auto& mesh : mMeshes) {
		delete mesh;
	}

	for(auto& iter:mTextureCache) {
		// 每个登记过的纹理 ID 释放一次
		sgl->deleteTexture(iter.second);
	}
}

bool Model::read(const std::string& path) {
	//assets/model/bag/bag.obj
	//assets/model/bag


	// 找路径里最后一个 / 的位置
	std::size_t lastIndex = path.find_last_of('/');
	// 截取从开头到最后一个斜杠（含斜杠）的部分
	// 例如传入的是 assets/model/bag/bag.obj，得到的 mRootPath 就是 "assets/model/bag/"
	mRootPath = path.substr(0, lastIndex + 1);

	// Assimp::Importer 是 assimp 的"一次性加载器"对象，ReadFile 返回场景指针
	Assimp::Importer importer;
	// - 三个后处理标志（aiProcess_* 是位标志，用 | 组合）：  
	//   - aiProcess_Triangulate：把所有多边形切分成三角形。软渲染器只画三角形（DRAW_TRIANGLES），四边形、多边形必须预处理；
	//   - aiProcess_FlipUVs：翻转 UV 的 v 轴。assimp 与 OpenGL 系渲染器的 UV 原点约定相反，不翻会导致贴图上下颠倒；
	//   - aiProcess_GenNormals：模型文件若没带法线（OBJ 常见），按面几何自动计算法线。法线是光照（LightShader）必需的数据。
	const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals);

	// 
	// 三个失败条件，任一命中就报错返回 false：
	// ┌────────────────────────────────────┬────────────────────────────────────────────────────────────┐
	// │                条件                 │                           含义                             │
	// ├────────────────────────────────────┼────────────────────────────────────────────────────────────┤
	// │ !scene                             │ 解析失败（文件不存在 / 格式不支持等），ReadFile 返回空指针         │
	// ├────────────────────────────────────┼────────────────────────────────────────────────────────────┤
	// │ mFlags & AI_SCENE_FLAGS_INCOMPLETE │ 文件被截断/损坏，只加载了部分数据                               │
	// ├────────────────────────────────────┼────────────────────────────────────────────────────────────┤
	// │ !scene->mRootNode                  │ 文件合法但没有根节点（空文件）                                  │
	// └────────────────────────────────────┴────────────────────────────────────────────────────────────┘
	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
	{
		std::cerr << "Error: model read fail: " << importer.GetErrorString() << std::endl;
		return false;
	}

	// 造一个"空根"
	mRootMesh = new Mesh({}, {}, 0, math::mat4f());
	// assimp 的整棵树挂到它下面
	processNode(mRootMesh, scene->mRootNode, scene);
	return true;
}

void Model::draw(LightShader* shader) {
	if (!mRootMesh) {
		std::cerr << "Error: model has not been loaded." << std::endl;
		assert(false);
		return;
	}

	// 从根、以单位矩阵启动递归
	// 位矩阵从根开始累积，沿树逐层乘 mLocalMatrix。
	// 有了固定根，Model::draw 就不用特判"第一层是谁" —— 树结构统一为"空根 → 节点层 → 几何叶子"，一切从根出发
	mRootMesh->draw(math::mat4f(), shader);
}

void Model::setModelMatrix(const math::mat4f& m) {
	if (!mRootMesh) {
		std::cerr << "Error: model has not been loaded." << std::endl;
		assert(false);
		return;
	}

	mRootMesh->mLocalMatrix = m;
}

//
// 把 assimp 的 aiNode 树逐层复制成本项目的 Mesh 树 —— 一个纯递归的深度优先遍历.   
//
// 三个参数就是递归的"上下文"：
// - parent —— 转换结果挂到哪个节点下（本项目树的父节点）；
// - ainode —— 当前正在转换的 assimp 节点（源树的节点）；
// - scene —— 全局场景，里面是共享的网格数组和材质，所有节点转换都要靠它。
//
// 递归调用的模式是"先转换自己，再转换子节点"（前序遍历）
void Model::processNode(Mesh* parent, aiNode* ainode, const aiScene* scene) {

	// 
	auto node = new Mesh({}, {}, 0, math::mat4f());
	// 把新节点挂到树里
	parent->addChild(node);

	//  
	// 树里每一个 aiNode（哪怕没有任何网格）都会对应一个 Mesh 对象.   
	// 模型文件里经常有大量无几何的中间节点（分组、骨骼关节、空变换），树的层次结构必须原样保留——因为每个节点的矩阵要沿树累乘，层级错了，世界矩阵就错了。
	// 

	// ainode->mTransformation 是 assimp 里这个节点"相对于父节点的变换"（位移/旋转/缩放）
	// assimp 的矩阵以 a/b/c/d 四行存，本项目 math::mat4f 是列主序存储，但这里直接按行填入 —— 因为旋转/缩放矩阵转置与否在几何形状上等价（只影响绕序，缩放无方向性），
	// 所以搬运时不需要转置。这张局部矩阵会在 draw 时沿树累乘.  
	node->mLocalMatrix = getMat4f(ainode->mTransformation);


	for (unsigned int i = 0; i < ainode->mNumMeshes; i++) {

		// aiNode 自己不直接持有几何，只持有索引数组 ainode->mMeshes；真正的网格数据统一存在 scene->mMeshes 里。
		// 所以取真实网格要两步：
		// 1. ainode->mMeshes[i] 拿索引
		// 2. scene->mMeshes[索引] 拿 aiMesh。   
		// 这是 assimp 的共享存储设计：多个节点可以引用同一个网格（比如复制粘贴的物体），数据只存一份。
		aiMesh* aimesh = scene->mMeshes[ainode->mMeshes[i]];   

		// processMesh 才是真正"生产几何"的地方 ：  
		// 提取顶点（位置/法线/UV）→ 提取面索引 → 查材质拿漫反射纹理 → new Mesh(顶点, 索引, 纹理, 单位矩阵)  
		// 构造函数里完成 VAO/VBO/EBO 创建和顶点属性装配.   
		auto mesh = processMesh(aimesh, scene);
		mMeshes.push_back(mesh);
		node->addChild(mesh);
	}


	// 对当前节点的每个子节点递归调用自身，parent 换成刚建好的 node —— 新节点成了下一层的父。
	// 递归到叶子（mNumChildren == 0）自然结束。
	for (unsigned int i = 0; i < ainode->mNumChildren; i++) {
		processNode(node, ainode->mChildren[i], scene);
	}
}


//
// 
// 
//
Mesh* Model::processMesh(aiMesh* aimesh, const aiScene* scene) {


	std::vector<Vertex> vertices;       // 顶点数据缓冲
	std::vector<unsigned int> indices;  // 索引数组
	uint32_t diffuseTexture = 0;        // 纹理 ID

	// 将 assimp 的 aiMesh 中所有原始顶点数据提取并转换为本项目的 Vertex 结构体.
	for (unsigned int i = 0; i < aimesh->mNumVertices; i++) {
		Vertex vertex;

		// 顶点坐标
		math::vec3f vector;
		vector.x = aimesh->mVertices[i].x;
		vector.y = aimesh->mVertices[i].y;
		vector.z = aimesh->mVertices[i].z;
		vertex.position = vector;

		// 法向量
		vector.x = aimesh->mNormals[i].x;
		vector.y = aimesh->mNormals[i].y;
		vector.z = aimesh->mNormals[i].z;
		vertex.normal = vector;

		// 纹理
		if (aimesh->mTextureCoords[0]) 
		{
			math::vec2f vec;
			vec.x = aimesh->mTextureCoords[0][i].x;
			vec.y = aimesh->mTextureCoords[0][i].y;
			vertex.texCoords = vec;
		}
		else {
			vertex.texCoords = math::vec2f(0.0f, 0.0f);
		}

	    // 顶点数据填入缓冲
		vertices.push_back(vertex);
	}

	// 将 assimp 的面数据展平为三角形索引数组. 
	for (unsigned int i = 0; i < aimesh->mNumFaces; i++) {

		// assimp 的索引是 "按面组织" 的 —— mFaces 是一个数组，每个 aiFace 包含一个三角形的三个顶点下标.  
		// 每三个连续元素是一个三角形，直接对应 glDrawElements 的 GL_TRIANGLES 模式——OpenGL 要求索引缓冲就是这样一个展平的一维数组
		// 为什么不直接存 aiFace 数组？ 因为 OpenGL 的 glBufferData(GL_ELEMENT_ARRAY_BUFFER, ...) 只接受连续的 unsigned int 内存块，不认 assimp 的二级结构，所以必须在 CPU 侧先展平 
		aiFace face = aimesh->mFaces[i];

		// mNumIndices 在哪里就是 3.  
		// 因为 Model::Read 函数中调用 importer.ReadFile 时传入的 aiProcess_Triangulate 宏.
		for (unsigned int j = 0; j < face.mNumIndices; j++) {
			indices.push_back(face.mIndices[j]);
		}
	}

	// 
	if (aimesh->mMaterialIndex >= 0) {
		aiMaterial* material = scene->mMaterials[aimesh->mMaterialIndex];
		diffuseTexture = processTexture(material, aiTextureType_DIFFUSE, scene);
	}

	return new Mesh(vertices, indices, diffuseTexture, math::mat4f());
}

uint32_t Model::processTexture(const aiMaterial* material, const aiTextureType& type, const aiScene* scene) 
{
	uint32_t texture = 0;

	//for texture
	aiString aiPath;
	Image* image = nullptr;

	// 读材质中的纹理路径
	material->Get(AI_MATKEY_TEXTURE(type, 0), aiPath);

	if (!aiPath.length) {
		return 0;
	}

	// 是否已经有了, 有了就直接返回
	auto iter = mTextureCache.find(std::string(aiPath.C_Str()));
	if (iter != mTextureCache.end()) {
		return iter->second;
	}

	// 
	// 从 assimp 的场景中查找嵌入式纹理.  
	// glTF 等格式允许把图片数据直接编码在模型文件内部（base64 或二进制 blob），而不是引用外部 .png/.jpg, 这些数据在 assimp 加载后存在 scene->mTextures 数组里.   
	// GetEmbeddedTexture(aiPath.C_Str()) 按纹理路径查找，找到则返回 aiTexture*，找不到返回 nullptr.  
	//
	// 	aiTexture 结构: 
	//    struct aiTexture {
	//       unsigned int mWidth;    // 图片宽度（像素）
	//       unsigned int mHeight;   // 图片高度（像素）
	//       aiTexel* pcData;        // 像素数据（RGBA）
	//    };
	const aiTexture* assimpTexture = scene->GetEmbeddedTexture(aiPath.C_Str());
	if (assimpTexture) {
		//
		// 嵌入式纹理: 内存解码
		//
		unsigned char* dataIn = reinterpret_cast<unsigned char*>(assimpTexture->pcData);
		uint32_t widthIn = assimpTexture->mWidth;
		uint32_t heightIn = assimpTexture->mHeight;
		std::string path = aiPath.C_Str();
		Image* image = Image::createImageFromMemory(path, dataIn, widthIn, heightIn);
		
		// 上传到渲染器
		texture = createTexture(image);

		Image::destroyImage(image);
	} else {
		//
		// 磁盘纹理: mRootPath + aiPath
		//
		std::string fullPath = mRootPath + aiPath.C_Str();
		Image* image = Image::createImage(fullPath);

		// 上传到渲染器
		texture = createTexture(image);

		Image::destroyImage(image);
	}

	// 登记
	mTextureCache.insert(std::make_pair(aiPath.C_Str(), texture));

	return texture;
}

uint32_t Model::createTexture(Image* image) {
	if (!image) {
		std::cerr << "Error: cannot create texture from invalid image." << std::endl;
		assert(false);
		return 0;
	}

	uint32_t texture = sgl->genTexture();    // 分配纹理对象，拿到 ID
	sgl->bindTexture(texture);         // 绑定为当前纹理
	sgl->texImage2D(image->mWidth, image->mHeight, image->mData);   // 上传像素数据到 GPU
	sgl->texParameter(TEXTURE_FILTER, TEXTURE_FILTER_LINEAR);              // 设置过滤/环绕参数  
	sgl->texParameter(TEXTURE_WRAP_U, TEXTURE_WRAP_REPEAT);
	sgl->texParameter(TEXTURE_WRAP_V, TEXTURE_WRAP_REPEAT);               
	sgl->bindTexture(0);   //  解绑

	return texture;
}


math::mat4f Model::getMat4f(aiMatrix4x4 value) {
	math::mat4f to;

	//the a,b,c,d in assimp is the row
	to.set(
		value.a1, value.a2, value.a3, value.a4,
		value.b1, value.b2, value.b3, value.b4,
		value.c1, value.c2, value.c3, value.c4,
		value.d1, value.d2, value.d3, value.d4
	);

	return to;
}
