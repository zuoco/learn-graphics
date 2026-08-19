#include <iostream>
#include <cstdlib>
#include <QGuiApplication>
#include <QCoreApplication>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QUrl>
#include "application/application.h"
#include "gpu/gpu.h"
#include "gpu/dataStructures.h"
#include "gpu/shader/lightShader.h"
#include "application/image.h"
#include "application/camera.h"
#include "ui/rendererbridge.h"

uint32_t WIDTH = 800;
uint32_t HEIGHT = 600;

Camera* camera = nullptr;

// 顶点数据对应的vbo
uint32_t interleavedVbo = 0;

// 立方体的indices
uint32_t ebo = 0;

// 顶点属性专用vao
uint32_t vao = 0;

// 使用的Shader
LightShader* shader = nullptr;
DirectionalLight directionalLight;
math::vec3f envLight;

// 使用的texture
uint32_t texture = 0;
Image* image = nullptr;

// mvp变换矩阵
math::mat4f modelMatrix;

void transform() {
	static float rotationAngle = 0.0f;
	rotationAngle += 0.01f;

	modelMatrix = math::translate(math::mat4f(), 0.0f, 0.0f, -4.0f)
		* math::rotate(math::mat4f(), rotationAngle, math::vec3f(0.0f, 1.0f, 0.0f));
}

void render() {
	transform();

	shader->mModelMatrix = modelMatrix;
	shader->mViewMatrix = camera->getViewMatrix();
	shader->mProjectionMatrix = camera->getProjectionMatrix();
	shader->mDiffuseTexture = texture;

	shader->mDirectionalLight = directionalLight;
	shader->mEnvLight = envLight;

	sgl->clear();
	sgl->useProgram(shader);

	sgl->bindVertexArray(vao);
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);
	
	sgl->drawElement(DRAW_TRIANGLES, 0, 36);
}

// 解析资源路径: 优先安装态(与可执行文件同目录), 其次开发态(当前工作目录)
std::string resolveAssetPath(const std::string& relativePath) {
	QString installedPath = QCoreApplication::applicationDirPath() + "/" + QString::fromStdString(relativePath);
	if (QFile::exists(installedPath)) {
		return installedPath.toStdString();
	}

	if (QFile::exists(QString::fromStdString(relativePath))) {
		return relativePath;
	}

	std::cerr << "找不到资源文件: " << relativePath << std::endl;
	std::cerr << "已尝试: " << installedPath.toStdString() << std::endl;
	std::cerr << "已尝试: " << relativePath << " (当前工作目录)" << std::endl;
	exit(EXIT_FAILURE);
}

void prepare() {
	camera = new Camera(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 100.0f, { 0.0f, 1.0f, 0.0f });
	app->setCamera(camera);
	camera->setSpeed(0.02f);

	shader = new LightShader();
	directionalLight.color = {1.0f, 1.0f, 1.0f};
	directionalLight.direction = {-1.0f, -0.3f, -0.7f};
	envLight = {0.1f, 0.1f, 0.1f};

	image = Image::createImage(resolveAssetPath("assets/textures/goku.jpg"));
	if (!image) {
		std::cerr << "纹理图片加载失败,程序退出" << std::endl;
		exit(EXIT_FAILURE);
	}

	texture = sgl->genTexture();
	sgl->bindTexture(texture);
	sgl->texImage2D(image->mWidth, image->mHeight, image->mData);
	sgl->texParameter(TEXTURE_FILTER, TEXTURE_FILTER_LINEAR);
	sgl->texParameter(TEXTURE_WRAP_U, TEXTURE_WRAP_REPEAT);
	sgl->texParameter(TEXTURE_WRAP_V, TEXTURE_WRAP_REPEAT);
	sgl->bindTexture(0); 

	// 立方体顶点, 每一行都是一个顶点: [坐标, 法向量, 纹理]
	// 每个顶点占 8 个 float，依次是 [x, y, z | nx, ny, nz | u, v].    
	//
	// [为什么立方体 8 个角却有 36 个顶点]:   
	// 因为一个角被 3 个面共享，而每个面需要自己的法线方向和 UV 坐标，没法共用一个顶点。
	// 所以每面 6 个顶点（2 个三角形 × 3 顶点），6 个面共 36 个，角点被重复存储。EBO 里的 indices 就是 0 ~ 35 顺序索引，和顶点一一对应。
	float vertices[] = {
		// positions                           // normals                               // texture coords
		-0.5f,   -0.5f,   -0.5f,   0.0f,     0.0f,    -1.0f,   0.0f,    0.0f,
		0.5f,    -0.5f,   -0.5f,  0.0f,    0.0f,   -1.0f,  1.0f,   0.0f,
		0.5f,   0.5f,   -0.5f,  0.0f,    0.0f,   -1.0f,  1.0f,   1.0f,
		0.5f,   0.5f,   -0.5f,  0.0f,    0.0f,   -1.0f,  1.0f,   1.0f,
		-0.5f,  0.5f,   -0.5f,  0.0f,    0.0f,   -1.0f,  0.0f,   1.0f,
		-0.5f,  -0.5f,  -0.5f,  0.0f,    0.0f,   -1.0f,  0.0f,   0.0f,

		-0.5f,  -0.5f,  0.5f,   0.0f,    0.0f,   1.0f,   0.0f,   0.0f,
		0.5f,   -0.5f,  0.5f,   0.0f,    0.0f,   1.0f,   1.0f,   0.0f,
		0.5f,   0.5f,   0.5f,   0.0f,    0.0f,   1.0f,   1.0f,   1.0f,
		0.5f,   0.5f,   0.5f,   0.0f,    0.0f,   1.0f,   1.0f,   1.0f,
		-0.5f,  0.5f,   0.5f,   0.0f,    0.0f,   1.0f,   0.0f,   1.0f,
		-0.5f,  -0.5f,  0.5f,   0.0f,    0.0f,   1.0f,   0.0f,   0.0f,

		-0.5f,  0.5f,   0.5f,   -1.0f,   0.0f,  0.0f,  1.0f,  0.0f,
		-0.5f, 0.5f,  -0.5f, -1.0f,  0.0f,  0.0f,  1.0f,  1.0f,
		-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
		-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
		-0.5f, -0.5f, 0.5f,  -1.0f,  0.0f,  0.0f,  0.0f,  0.0f,
		-0.5f, 0.5f,  0.5f,  -1.0f,  0.0f,  0.0f,  1.0f,  0.0f,

		0.5f,  0.5f,  0.5f,  1.0f,   0.0f,  0.0f,  1.0f,  0.0f,
		0.5f,  0.5f,  -0.5f, 1.0f,   0.0f,  0.0f,  1.0f,  1.0f,
		0.5f,  -0.5f, -0.5f, 1.0f,   0.0f,  0.0f,  0.0f,  1.0f,
		0.5f,  -0.5f, -0.5f, 1.0f,   0.0f,  0.0f,  0.0f,  1.0f,
		0.5f,  -0.5f, 0.5f,  1.0f,   0.0f,  0.0f,  0.0f,  0.0f,
		0.5f,  0.5f,  0.5f,  1.0f,   0.0f,  0.0f,  1.0f,  0.0f,

		-0.5f, -0.5f, -0.5f, 0.0f,   -1.0f, 0.0f,  0.0f,  1.0f,
		0.5f,  -0.5f, -0.5f, 0.0f,   -1.0f, 0.0f,  1.0f,  1.0f,
		0.5f,  -0.5f, 0.5f,  0.0f,   -1.0f, 0.0f,  1.0f,  0.0f,
		0.5f,  -0.5f, 0.5f,  0.0f,   -1.0f, 0.0f,  1.0f,  0.0f,
		-0.5f, -0.5f, 0.5f,  0.0f,   -1.0f, 0.0f,  0.0f,  0.0f,
		-0.5f, -0.5f, -0.5f, 0.0f,   -1.0f, 0.0f,  0.0f,  1.0f,

		-0.5f, 0.5f,  -0.5f, 0.0f,   1.0f,  0.0f,  0.0f,  1.0f,
		0.5f,  0.5f,  -0.5f, 0.0f,   1.0f,  0.0f,  1.0f,  1.0f,
		0.5f,  0.5f,  0.5f,  0.0f,   1.0f,  0.0f,  1.0f,  0.0f,
		0.5f,  .5f,   0.5f,  0.0f,   1.0f,  0.0f,  1.0f,  0.0f,
		-0.5f, 0.5f,  0.5f,  0.0f,   1.0f,  0.0f,  0.0f,  0.0f,
		-0.5f, 0.5f,  -0.5f, 0.0f,   1.0f,  0.0f,  0.0f,  1.0f
	};

	uint32_t indices[] = {
		0, 1, 2, 3, 4, 5,
		6, 7, 8, 9, 10, 11,
		12,13,14,15,16,17,
		18,19,20,21,22,23,
		24,25,26,27,28,29,
		30,31,32,33,34,35
	};

	// 创建indices对应ebo
	ebo = sgl->genBuffer();
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);
	sgl->bufferData(ELEMENT_ARRAY_BUFFER, sizeof(uint32_t) * 36, indices);
	sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, 0);

	// 总的交错式vbo
	interleavedVbo = sgl->genBuffer();
	sgl->bindBuffer(ARRAY_BUFFER, interleavedVbo);
	sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 288, vertices);

	// 创建vao，绑定
	vao = sgl->genVertexArray();
	sgl->bindVertexArray(vao);
	sgl->bindBuffer(ARRAY_BUFFER, interleavedVbo);

	//position
	sgl->vertexAttributePointer(0, 3, 8 * sizeof(float), 0);

	//color
	sgl->vertexAttributePointer(1, 4, 8 * sizeof(float), 3 * sizeof(float));

	//uv
	sgl->vertexAttributePointer(2, 2, 8 * sizeof(float), 6 * sizeof(float));

	sgl->bindBuffer(ARRAY_BUFFER, 0);
	sgl->bindVertexArray(0);
}


int main(int argc, char** argv)
{
    QGuiApplication appQt(argc, argv);

    // --------------------------------------------------------
    // 初始化你的软件渲染器
    // --------------------------------------------------------

    app->initApplication(WIDTH, HEIGHT);

    sgl->initSurface(WIDTH, HEIGHT);

    prepare();

    // --------------------------------------------------------
    // QML Engine
    // --------------------------------------------------------

    QQmlApplicationEngine engine;

    // --------------------------------------------------------
    // C++ <-> QML Bridge 
	// - bridge 是一个非拥有的裸指针（borrowed pointer），只是借给你看一下；
    // - 真正的单例实例由 QQmlApplicationEngine（engine）内部持有 —— 它按 “模块名 SoftRenderer + 类型名 RendererBridge” 把实例缓存在引擎自己的单例表里。  
	// - qml 中的单例对象名称就是 RendererBridge
    // --------------------------------------------------------
    auto* bridge = engine.singletonInstance<RendererBridge*>(
        u"SoftRenderer",
        u"RendererBridge"
    );

    if (!bridge) {
        std::cerr << "无法创建 RendererBridge 单例" << std::endl;
        return -1;
    }


    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &appQt,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
    );

	// --------------------------------------------------------
    // 加载 QML
    // --------------------------------------------------------   
    engine.loadFromModule(
        "SoftRenderer",
        "Main"
    );

    // --------------------------------------------------------
    // Qt Event Loop, 事件循环启动, 开始处理窗口事件
    // --------------------------------------------------------
    const int exitCode = appQt.exec();

    // --------------------------------------------------------
    // GPU / Renderer cleanup
    // --------------------------------------------------------

    delete shader;
    shader = nullptr;

    Image::destroyImage(image);
    image = nullptr;

    if (sgl) {
        sgl->deleteTexture(texture);
    }

    delete camera;
    camera = nullptr;

    return exitCode;
}
