#include "camera.h"

Camera::Camera(float fovy, float aspect, float n, float f, const math::vec3f& top) {
	mTop = top;
	mProjectionMatrix = math::perspective(fovy, aspect, n, f);
	update();
}

Camera::~Camera() {}

void Camera::onRMouseDown(const int& x, const int& y) {
	mMouseMoving = true;
	mCurrentMouseX = x;
	mCurrentMouseY = y;
}

void Camera::onRMouseUp(const int& x, const int& y) {
	mMouseMoving = false;
}



void Camera::onMouseMove(const int& x, const int& y) {
    //
    // 它按四步工作：
    //
    // 1. 检查拖拽开关。只有当 mMouseMoving 为 true（右键处于按住状态）时才处理；平时移动鼠标直接忽略，不会误转相机。
    // 2. 计算像素增量。用当前坐标减去上一次记录的 mCurrentMouseX/Y，得到这段移动的位移量。这就是"增量式"处理——只关心鼠标动了多少，不关心它此刻在屏幕哪个绝对位置。
    // 3. 更新基准坐标。把当前 x、y 写回 mCurrentMouseX/Y，作为下一次移动事件的参考点，保证每次算的都是相邻两次事件之间的增量。
    // 4. 驱动旋转。水平增量交给 yaw(xOffset)，垂直增量交给 pitch(-yOffset)。这里的负号是屏幕坐标和相机坐标的适配：
    //    屏幕 y 轴向下增长，鼠标上移时 yOffset 为负，取反后让mPitch 增大，实现"鼠标上推看天"；水平方向则符号一致，鼠标右移直接让视线右转。
    //
    // 一个值得注意的特性：因为 pitch/yaw 内部是 mPitch/mYaw += offset * mSensitivity，所以旋转角度只取决于鼠标累计移动了多少像素，
    // 与帧率、事件频率无关（前提是移动事件不丢）。这跟键盘移动的 mSpeed（每帧固定位移）形成对比，后者是帧率依赖的。
    //
	if (mMouseMoving) {
		int xOffset = x - mCurrentMouseX;
		int yOffset = y - mCurrentMouseY;

		mCurrentMouseX = x;
		mCurrentMouseY = y;

		pitch(-yOffset);
		yaw(xOffset);
	}
}

void Camera::onKeyDown(const uint32_t& key) {
	switch (key) {
	case KEY_W:
		mMoveState |= MOVE_FRONT;
		break;
	case KEY_A:
		mMoveState |= MOVE_LEFT;
		break;
	case KEY_S:
		mMoveState |= MOVE_BACK;
		break;
	case KEY_D:
		mMoveState |= MOVE_RIGHT;
		break;
	default:
		break;
	}
}

void Camera::onKeyUp(const uint32_t& key) {
	switch (key) {
	case KEY_W:
		mMoveState &= ~MOVE_FRONT;
		break;
	case KEY_A:
		mMoveState &= ~MOVE_LEFT;
		break;
	case KEY_S:
		mMoveState &= ~MOVE_BACK;
		break;
	case KEY_D:
		mMoveState &= ~MOVE_RIGHT;
		break;
	default:
		break;
	}
}

void Camera::pitch(int yoffset) {
	mPitch += yoffset * mSensitivity;

	if (mPitch >= 89.0f)
	{
		mPitch = 89.0f;
	}

	if (mPitch <= -89.0f)
	{
		mPitch = -89.0f;
	}

	mFront.y = sin(DEG2RAD(mPitch));
	mFront.x = cos(DEG2RAD(mYaw)) * cos(DEG2RAD(mPitch));
	mFront.z = sin(DEG2RAD(mYaw)) * cos(DEG2RAD(mPitch));

	mFront = math::normalize(mFront);
}

void Camera::yaw(int xoffset) {
	mYaw += xoffset * mSensitivity;

	mFront.y = sin(DEG2RAD(mPitch));
	mFront.x = cos(DEG2RAD(mYaw)) * cos(DEG2RAD(mPitch));
	mFront.z = sin(DEG2RAD(mYaw)) * cos(DEG2RAD(mPitch));

	mFront = math::normalize(mFront);
}

void Camera::update() {
	//将各个方向的可能进行汇总，得到一个最终移动方向
	math::vec3f moveDirection = {0.0f, 0.0f, 0.0f};

	math::vec3f front = mFront;
	math::vec3f right = math::normalize(cross(mFront, mTop));

	if (mMoveState & MOVE_FRONT) {
		moveDirection += front;
	}

	if (mMoveState & MOVE_BACK) {
		moveDirection += -front;
	}

	if (mMoveState & MOVE_LEFT) {
		moveDirection += -right;
	}

	if (mMoveState & MOVE_RIGHT) {
		moveDirection += right;
	}

	if (math::lengthSquared(moveDirection) != 0) {
		moveDirection = math::normalize(moveDirection);
		mPosition += mSpeed * moveDirection;
	}

	mViewMatrix = math::lookAt<float>(mPosition, mPosition + mFront, mTop);
}
