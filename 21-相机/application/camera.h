#pragma once
#include "../global/base.h"
#include "../math/math.h"

// 每一位代表一个方向，互不干扰。按键事件只负责置位和清位,
// 按下时把对应位"或"进去, 松开时把对应位"与"掉,
// 多个键同时按下, 位掩码天然支持组合.
#define NO_MOVE 0
#define MOVE_LEFT 0x001
#define MOVE_RIGHT 0x002
#define MOVE_FRONT 0x004
#define MOVE_BACK 0x008

class Camera {
public:
	Camera(float fovy, float aspect, float n, float f, const math::vec3f& top);
	~Camera();

public:
    // [鼠标右键按下事件的处理函数]:
    // 作用是在 "按住右键拖拽旋转视角" 这个交互开始时，开启旋转模式并记录按下位置( mCurrentMouseX、mCurrentMouseY )。
	void onRMouseDown(const int& x, const int& y);

	// [鼠标右键松开事件的处理函数]:
	// 作用是结束"按住右键拖拽旋转视角"的状态.
	// 只做 mMouseMoving = false，不清理坐标——因为下一次 onRMouseDown 会重新记录基准点，所以坐标不需要在这里清空
	void onRMouseUp(const int& x, const int& y);

	// [鼠标移动事件的处理函数]:
	// 是真正把鼠标位移转换成视角旋转的地方.
	void onMouseMove(const int& x, const int& y);

	// [键盘按键按下事件的处理函数]:
	// 负责把 W/A/S/D 四个移动键的按下状态记录到 mMoveState 位掩码里.
	// 它的处理逻辑很直接：根据传入的 key（键码）找到对应的方向标志位，用按位或 |= 把这一位置为 1。
	// KEY_W/A/S/D 等宏定义在 global/base.h 里，取的是大写字母的 ASCII 码（如 KEY_W 0x57、KEY_A 0x41）。
	void onKeyDown(const uint32_t& key);

	// [键盘按键松开事件的处理函数]:
	// 职责与 onKeyDown 正好相反——把 W/A/S/D 对应的方向位从 mMoveState 中清除.
	//
	void onKeyUp(const uint32_t& key);

	// [每帧更新函数]:
	// 是整个 Camera 类的汇总结算点：它读取之前积累的所有输入状态（mMoveState、mFront、mPosition），更新相机位置，并重建视图矩阵.
	void update();

	math::mat4f getViewMatrix()const { return mViewMatrix; }
	math::mat4f getProjectionMatrix()const { return mProjectionMatrix; }

private:
    // [处理相机俯仰旋转的私有函数]:
    // 把鼠标垂直方向(屏幕竖直方向)的位移换算成俯仰角变化，并据此重算视线方向 mFront.
	void pitch(int yoffset);

	// [处理相机水平旋转（偏航）的私有函数]:
	// 把鼠标水平方向的位移换算成偏航角变化，并据此重算视线方向 mFront.
	void yaw(int xoffset);

private:
    // [视图矩阵]:
    // 把顶点从"世界空间坐标"变换到"相机空间（观察空间）坐标"。
    // 变换完成后，相机本身成为新的坐标系原点，并且相机看向 -Z 方向。
	math::mat4f mViewMatrix;

	// [投影矩阵]:
	// 把"相机空间（观察空间）"里的顶点进一步变换到"裁剪空间（Clip Space）"。
	// 它描述的是相机镜头的属性 —— 视锥体的形状，跟相机站在哪里、朝哪里看无关，
	// 所以和每帧都变的 mViewMatrix 不同，它只在构造时算一次。
	math::mat4f mProjectionMatrix;

	// [相机在世界空间中的位置]:
	// 也就是观察者（人眼）站在世界的哪个坐标点上。它和朝向无关，是纯粹的平移量，初始值在 application/camera.h:42 里定义为：
    // math::vec3f mPosition{ 0.0f, 0.0f, 0.0f }; 也就是说启动时相机站在世界原点 (0,0,0)。
	math::vec3f	mPosition{ 0.0f,0.0f,0.0f };

	// [相机视线方向]:
	// 表示相机在世界空间里"正在看向哪个方向"。它是一个单位向量，只有方向、没有长度.
	// { 0.0f, 0.0f, -1.0f } 表示 启动时相机朝 -Z 方向看，符合本仓库使用的 OpenGL 右手系约定。
	math::vec3f	mFront{ 0.0f,0.0f,-1.0f };

	// [相机的"上"参考向量]:
	// 告诉相机"世界的上方在哪边"。
	math::vec3f	mTop{ 0.0f,1.0f,0.0f };

	// [相机的移动速度]:
	// 每帧沿着移动方向前进的距离。
	float		mSpeed = { 0.01f };

	// [相机的俯仰角]:
	// 单位是度，表示视线在竖直方向上抬/低了多少——抬头看天、低头看地就是靠它.
	// 初始为 0，表示视线是水平的, 它由 pitch() 在鼠标竖直拖动时更新.
	float		mPitch{ 0.0f };

	// [偏航角]:
	// 位是度，表示视线在水平方向上转了多少——左转、右转就靠它。
	// 初始设为 -90° 是个有意的约定：把它代入 mFront 的换算公式，cos(-90°) = 0、sin(-90°) = -1，
	// 正好得到视线方向 (0, 0, -1)，即"面向 -Z 轴"，和 mFront 的初始值自洽。
	float		mYaw{ -90.0f };

	// [鼠标灵敏度]:
	// 表示鼠标每移动 1 个像素，视角转动多少度。
	// 它的单位是"度/像素"。在 onMouseMove() 里算出这一帧鼠标移动的像素偏移量后，pitch() 和 yaw() 都用它把像素量换算成角度量.
	// 比如鼠标水平拖了 30 像素，mYaw 就增加 30 × 0.1 = 3 度。灵敏度越大，同样的鼠标位移转的视角越大，转得越快。
	float		mSensitivity{ 0.1f };

	// [键盘移动状态的位掩码]:
	// 记录当前哪些移动键正处于按下状态。
	// 具体见枚举注释
	uint32_t	mMoveState{ NO_MOVE };

	// [鼠标右键当前是否处于按住状态]:
	// 表示鼠标右键当前是否处于按住状态，也就是"拖拽旋转视角"模式是否激活。
	// 它由 onRMouseDown 和 onRMouseUp 两个事件配合置位和复位
	bool		mMouseMoving{ false };

	// [最近一次记录到的鼠标坐标(X, Y)]:
	// 作用是当"上一个采样点"，用来计算两次鼠标移动事件之间的位移增量。
	// 在 onMouseMove() 里, 先拿当前坐标减去上次记录的坐标得到这一段的偏移量，
	// 转完角度后，再把当前坐标存回 ( mCurrentMouseX, mCurrentMouseY )， 作为下一次事件的基准。
	//
	// 之所以要存坐标做差、而不是直接用鼠标绝对坐标，是因为绝对坐标依赖鼠标在屏幕/窗口里的位置，不同时刻、不同窗口位置下没有可比性；
	// 而视角旋转只关心"鼠标动了多少"，增量式处理天然只依赖相邻两帧的差值，结果与鼠标从哪开始无关。
	// 它还有一次特殊赋值在 onRMouseDown() 里, 按下右键时把基准坐标重置为按下位置，这样"上次松手后鼠标已经漂到别处"的位移不会被算进新一段拖拽里，
	// 避免按下瞬间视角猛跳一下。
	int			mCurrentMouseX{ 0 };
	int			mCurrentMouseY{ 0 };
};
