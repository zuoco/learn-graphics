#include "camera.h"

namespace {
	// 物体三角形在物体原点上方的局部 z 偏移：相机与目标重合时仍能按三角形平面计算 1:1 缩放
	constexpr float OBJECT_REFERENCE_DEPTH = 1.0f;

	// 环绕退化判定：相机与目标点距离小于该值时按"原地转头"处理
	constexpr float ORBIT_EPSILON = 1e-4f;

	// [方向码转位掩码]: 统一 onKeyDown/onKeyUp 的方向映射
	uint32_t getPanDirectionBit(const int& direction) {
		switch (direction) {
		case PAN_DIRECTION_UP:
			return PAN_MOVE_UP;
		case PAN_DIRECTION_DOWN:
			return PAN_MOVE_DOWN;
		case PAN_DIRECTION_LEFT:
			return PAN_MOVE_LEFT;
		case PAN_DIRECTION_RIGHT:
			return PAN_MOVE_RIGHT;
		default:
			return 0;
		}
	}
}

Camera::Camera(float fovy, float aspect, float n, float f, const math::vec3f& top) {
	mTop = top;
	mFovY = fovy;
	mProjectionMatrix = math::perspective(fovy, aspect, n, f);
	update(0.0f);
}

Camera::~Camera() {}

float Camera::worldUnitsPerPixel(float depth, float viewportHeight) const {
	return 2.0f * depth * std::tan(DEG2RAD(mFovY * 0.5f)) / viewportHeight;
}

void Camera::onWheelScroll(float deltaY, const math::vec3f& target) {
	// 滚轮缩放：相机沿着看的方向靠近或远离目标
	const float ZOOM_STEP_BASE = 0.85f;		// 每滚一格，距离变成原来的 0.85 倍
	const float ZOOM_NOTCH_DELTA = 60.0f;	// 相机把 60 当成一格滚轮
	const float MIN_ZOOM_DISTANCE = 0.2f;	// 离目标最近不能小于 0.2
	const float MAX_ZOOM_DISTANCE = 20.0f;	// 离目标最远不能超过 20

	// 现在离目标点有多远
	float distance = math::length(target - mPosition);			       
	// 改变距离: 滚了多少格就乘多少次 0.85：往上滚变近，往下滚变远
	distance *= std::pow(ZOOM_STEP_BASE, deltaY / ZOOM_NOTCH_DELTA);	

	if (distance < MIN_ZOOM_DISTANCE) {					// 算完发现太近了
		distance = MIN_ZOOM_DISTANCE;					// 就按最近距离算
	}
	if (distance > MAX_ZOOM_DISTANCE) {					// 算完发现太远了
		distance = MAX_ZOOM_DISTANCE;					// 就按最远距离算
	}

	mPosition = target - mFront * distance;		// 按新距离把相机放到目标前面，还是看着目标
	update(0.0f);							 // 重新算视图矩阵，画面立刻按新位置显示
}

void Camera::onOrbitDown(const int& x, const int& y) {
	mOrbitMoving = true;
	mCurrentMouseX = x;
	mCurrentMouseY = y;
}

void Camera::onOrbitUp() {
	mOrbitMoving = false;
}

void Camera::onPanDown(const int& x, const int& y) {
	mPanMoving = true;
	mCurrentMouseX = x;
	mCurrentMouseY = y;
}

void Camera::onPanUp() {
	mPanMoving = false;
}

void Camera::onMouseMove(const int& x, const int& y, float viewportHeight) {
	// 环绕优先于平移：同时激活时只处理环绕
	if (mOrbitMoving) {
		int dx = x - mCurrentMouseX;
		int dy = y - mCurrentMouseY;
		mCurrentMouseX = x;
		mCurrentMouseY = y;

		// 与物体侧同样的增量合成，随后把共轭 R^-1 作用到相机位姿
		math::quat qYaw = math::quatFromAxisAngle(getUp(), -dx * mSensitivity);
		math::quat qPitch = math::quatFromAxisAngle(getRight(), dy * mSensitivity);
		mOrbitRotation = math::quatNormalize(math::quatMul(math::quatMul(qYaw, qPitch), mOrbitRotation));

		math::vec3f offset = mPosition - mOrbitTarget;
		if (math::length(offset) <= ORBIT_EPSILON) {
			// 相机与目标重合：位置不动，原地转头
			mFront = math::normalize(rotateVectorByOrbit(mFront));
		} else {
			// 绕目标点轨道旋转，视线始终指向目标
			offset = rotateVectorByOrbit(offset);
			mPosition = mOrbitTarget + offset;
			mFront = math::normalize(mOrbitTarget - mPosition);
		}
		return;
	}

	if (mPanMoving) {
		int dx = x - mCurrentMouseX;
		int dy = y - mCurrentMouseY;
		mCurrentMouseX = x;
		mCurrentMouseY = y;

		// 相机反向平移，画面内容与光标同向移动
		float depth = math::dot(mOrbitTarget - mPosition, mFront) + OBJECT_REFERENCE_DEPTH;
		float scale = worldUnitsPerPixel(depth, viewportHeight);
		mPosition -= getRight() * ((float)dx * scale);
		mPosition -= getUp() * ((float)dy * scale);
	}
}

void Camera::onKeyDown(const int& direction) {
	mKeyState |= getPanDirectionBit(direction);
}

void Camera::onKeyUp(const int& direction) {
	mKeyState &= ~getPanDirectionBit(direction);
}

void Camera::update(float dt) {
	math::vec3f direction(0.0f, 0.0f, 0.0f);

	// 软件渲染器把世界 +Y 画在屏幕下方，所以屏幕上移对应 -cameraUp
	if (mKeyState & PAN_MOVE_UP) {
		direction -= getUp();
	}
	if (mKeyState & PAN_MOVE_DOWN) {
		direction += getUp();
	}
	if (mKeyState & PAN_MOVE_LEFT) {
		direction -= getRight();
	}
	if (mKeyState & PAN_MOVE_RIGHT) {
		direction += getRight();
	}

	if (math::lengthSquared(direction) != 0.0f) {
		direction = math::normalize(direction);
		// 相机反向平移，画面内容与按键方向一致
		mPosition -= direction * (mKeySpeed * dt);
	}

	// 生成把世界坐标变成相机坐标的矩阵
	mViewMatrix = math::lookAt<float>(mPosition, mPosition + mFront, mTop);
}

math::vec3f Camera::rotateVectorByOrbit(const math::vec3f& v) const {
	// quatToMat4 输出旋转矩阵，转置即逆矩阵
	math::mat4f invRotation = math::transpose(math::quatToMat4(mOrbitRotation));
	math::vec4f rotated = invRotation * math::vec4f(v.x, v.y, v.z, 0.0f);
	return math::vec3f(rotated.x, rotated.y, rotated.z);
}
