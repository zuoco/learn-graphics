#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <iostream>
#include <limits.h>
#include <string>
#include <unistd.h>
#include "gpu/gpu.h"
#include "gpu/dataStructures.h"
#include "gpu/shader/lightShader.h"
#include "application/image.h"
#include "application/camera.h"
#include "application/model.h"
#include "application/application.h"
#include "ui/rendererbridge.h"

uint32_t WIDTH = 1200;
uint32_t HEIGHT = 900;

Camera* camera = nullptr;
LightShader* shader = nullptr;
DirectionalLight directionalLight;
math::vec3f envLight;
Model* model = nullptr;

float angle = 0;

std::string getExecutableDir() {
	char executablePath[PATH_MAX] = {};
	ssize_t pathLength = readlink("/proc/self/exe", executablePath, sizeof(executablePath) - 1);
	if (pathLength <= 0) {
		std::cerr << "Error: failed to resolve executable path." << std::endl;
		return ".";
	}

	executablePath[pathLength] = '\0';
	std::string path(executablePath);
	size_t slashPos = path.find_last_of('/');
	if (slashPos == std::string::npos) {
		return ".";
	}

	return path.substr(0, slashPos);
}

void transform() {
	angle -= 0.02f;
	auto rotateMatrix = math::rotate(math::mat4f(), angle, { 0.0f, 1.0f, 0.0f });
	auto translateMatrix = math::translate(math::mat4f(), 0.0f, -2.0f, -5.0f);
	auto m = translateMatrix * rotateMatrix;

	// 缩放
	m = math::scale(m, 0.5f, 0.5f, 0.5f);
	model->setModelMatrix(m);
}

void render() {
	transform();

	shader->mViewMatrix = camera->getViewMatrix();
	shader->mProjectionMatrix = camera->getProjectionMatrix();

	shader->mDirectionalLight = directionalLight;
	shader->mEnvLight = envLight;

	sgl->clear();
	sgl->useProgram(shader);
	model->draw(shader);
}

bool prepare() {
	camera = new Camera(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 1000.0f, { 0.0f, 1.0f, 0.0f });
	APP->setCamera(camera);

	shader = new LightShader();
	directionalLight.color = { 1.0f, 1.0f, 1.0f };
	directionalLight.direction = { -1.0f, -0.5f, -0.7f };
	envLight = { 0.5f, 0.5f, 0.5f };

	sgl->enable(CULL_FACE);

	// 读取模型文件, 
	model = new Model();
	const std::string modelPath = getExecutableDir() + "/assets/model/dinosaur/source/Rampaging T-Rex.glb";
	if (!model->read(modelPath)) {
		delete model;
		model = nullptr;
		delete shader;
		shader = nullptr;
		delete camera;
		camera = nullptr;
		return false;
	}
	//model->read("assets/model/Fist Fight B.fbx");
	//model->read("assets/model/bag/backpack.obj");

	return true;
}

int main(int argc, char* argv[]) {
	QGuiApplication appQt(argc, argv);

	// Initialize GPU surface (internal buffer allocation)
	sgl->initSurface(WIDTH, HEIGHT);

	if (!prepare()) {
		return -1;
	}

	// --------------------------------------------------------
	// QML Engine
	// --------------------------------------------------------

	QQmlApplicationEngine engine;

	// --------------------------------------------------------
	// C++ <-> QML Bridge
	// - bridge 是一个非拥有的裸指针（borrowed pointer），只是借给你看一下；
	// - 真正的单例实例由 QQmlApplicationEngine（engine）内部持有 —— 它按 “模块名 SoftRenderer24 + 类型名 RendererBridge” 把实例缓存在引擎自己的单例表里。
	// - qml 中的单例对象名称就是 RendererBridge
	// --------------------------------------------------------
	auto* bridge = engine.singletonInstance<RendererBridge*>(
		u"SoftRenderer24",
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
		"SoftRenderer24",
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

	delete camera;
	camera = nullptr;

	delete model;
	model = nullptr;

	return exitCode;
}
