#pragma once
#include "../global/base.h"
#include "../math/math.h"

// 屏幕平面方向位，可同时按住多个方向键
#define PAN_MOVE_UP 0x01
#define PAN_MOVE_DOWN 0x02
#define PAN_MOVE_LEFT 0x04
#define PAN_MOVE_RIGHT 0x08

// 键盘方向码：0=上 1=下 2=左 3=右，与 ui/main.qml 的 keyDirection 返回值一致
static constexpr int PAN_DIRECTION_UP = 0;
static constexpr int PAN_DIRECTION_DOWN = 1;
static constexpr int PAN_DIRECTION_LEFT = 2;
static constexpr int PAN_DIRECTION_RIGHT = 3;


/**
 *  视图变化最终都是调用 update 来实现, 而update最终就是更新视图矩阵.  
 */
class Camera {
public:
	Camera(float fovy, float aspect, float n, float f, const math::vec3f& top);
	~Camera();

public:
	// [Ctrl + 左键环绕开始]
	void onOrbitDown(const int& x, const int& y);

	// [Ctrl + 左键环绕结束]
	void onOrbitUp();

	// [中键平移开始]
	void onPanDown(const int& x, const int& y);

	// [中键平移结束]
	void onPanUp();

	// [鼠标移动]: 按当前激活的手势处理环绕或平移
	void onMouseMove(const int& x, const int& y, float viewportHeight);

	// [键盘方向键]: 0=上 1=下 2=左 3=右
	void onKeyDown(const int& direction);
	void onKeyUp(const int& direction);

	/** [每帧更新]: 每一帧重新算视图矩阵
	 *  @param dt  上一帧到这一帧的时间（秒），保证移动速度与帧率无关
	 */
	void update(float dt);

	math::mat4f getViewMatrix()const { return mViewMatrix; }
	math::mat4f getProjectionMatrix()const { return mProjectionMatrix; }

	// [相机在世界空间中的位置]
	math::vec3f getPosition()const { return mPosition; }

	// [相机视线方向]
	math::vec3f getFront()const { return mFront; }

	// [相机右方向]: 由视线与上参考向量叉乘得到
	math::vec3f getRight()const { return math::normalize(math::cross(mFront, mTop)); }

	// [相机上方向]: 由右方向与视线叉乘得到，保证三者正交
	math::vec3f getUp()const { return math::normalize(math::cross(getRight(), mFront)); }

	// [垂直视场角]
	float getFovY()const { return mFovY; }

	// [给定深度平面上的世界单位/像素]
	float worldUnitsPerPixel(float depth, float viewportHeight)const;


	/** [滚轮缩放]: 相机沿着视线方向靠近或远离目标
	 *
	 *  每滚一格，相机到目标的距离变成原来的 0.85 倍，
	 *  但最近不能小于 0.2、最远不能超过 20，
	 *  移动后相机还是看着原来的目标。
	 *
	 *  @param deltaY  滚轮滚了多少（Qt 的 angleDelta.y/2，一格约 60）
	 *  @param target  盯着看的目标点（物体世界原点）
	 */
	void onWheelScroll(float deltaY, const math::vec3f& target);

	// [中键是否按住]: 用于屏蔽缩放
	bool isPanActive()const { return mPanMoving; }

	// [环绕/缩放目标点]: 物体世界原点
	math::vec3f getOrbitTarget()const { return mOrbitTarget; }

private:
	// [把当前轨道旋转的共轭 R^-1 作用到向量]: 用转置矩阵实现（旋转矩阵转置=逆）
	math::vec3f rotateVectorByOrbit(const math::vec3f& v)const;

private:
	// [视图矩阵]: 把顶点从世界空间变换到相机空间
	math::mat4f mViewMatrix;

	// [投影矩阵]: 只在构造时算一次
	math::mat4f mProjectionMatrix;

	// [垂直视场角]
	float		mFovY{ 60.0f };

	// [相机在世界空间中的位置]
	math::vec3f	mPosition{ 0.0f,0.0f,0.0f };

	// [相机视线方向]: 启动时朝 -Z 看
	math::vec3f	mFront{ 0.0f,0.0f,-1.0f };

	// [相机的"上"参考向量]
	math::vec3f	mTop{ 0.0f,1.0f,0.0f };

	// [环绕/缩放目标点]: 物体固定在世界原点
	math::vec3f	mOrbitTarget{ 0.0f,0.0f,0.0f };

	// [相机相对目标点的轨道旋转]
	math::quat	mOrbitRotation;

	// [环绕是否进行中]
	bool		mOrbitMoving{ false };

	// [平移是否进行中]
	bool		mPanMoving{ false };

	// [最近一次记录到的鼠标坐标]: 用作相邻两次事件的增量基准
	int			mCurrentMouseX{ 0 };
	int			mCurrentMouseY{ 0 };

	// [键盘方向位掩码]
	uint32_t	mKeyState{ 0 };

	// [环绕灵敏度]: 0.05 度/像素，转换为弧度
	float		mSensitivity{ DEG2RAD(0.05f) };

	// [键盘平移速度]: 世界单位/秒
	float		mKeySpeed{ 0.6f };
};
