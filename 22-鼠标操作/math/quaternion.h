#pragma once
#include "vector.h"
#include "matrix.h"

namespace math {
	// 约定说明：本文件函数使用 camelCase（quatMul、quatToMat4 等），
	// 与 math/ 中其他小写辅助函数不同，便于与四元数类型 quat 对应。

	// [四元数结构体]: 表示 w + xi + yj + zk，默认是单位四元数(无旋转)
	struct quat {
		float x, y, z, w;

		quat() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
		quat(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
	};

	// [单位四元数]
	inline quat quatIdentity() {
		return quat(0.0f, 0.0f, 0.0f, 1.0f);
	}

	// [绕任意轴旋转]: angle 单位为弧度
	inline quat quatFromAxisAngle(const vec3f& axis, float angle) {
		vec3f a = normalize(axis);
		float half = angle * 0.5f;
		float s = std::sin(half);
		return quat(a.x * s, a.y * s, a.z * s, std::cos(half));
	}

	// [四元数乘法]: 结果表示先应用 q2、再应用 q1
	inline quat quatMul(const quat& q1, const quat& q2) {
		return quat(
			q1.w * q2.x + q1.x * q2.w + q1.y * q2.z - q1.z * q2.y,
			q1.w * q2.y - q1.x * q2.z + q1.y * q2.w + q1.z * q2.x,
			q1.w * q2.z + q1.x * q2.y - q1.y * q2.x + q1.z * q2.w,
			q1.w * q2.w - q1.x * q2.x - q1.y * q2.y - q1.z * q2.z
		);
	}

	// [四元数归一化]
	inline quat quatNormalize(const quat& q) {
		float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
		if (len <= 0.0f) {
			return quatIdentity();
		}
		float inv = 1.0f / len;
		return quat(q.x * inv, q.y * inv, q.z * inv, q.w * inv);
	}

	// [四元数转旋转矩阵]: 使用标准旋转矩阵转换
	inline mat4f quatToMat4(const quat& q) {
		quat n = quatNormalize(q);
		float x = n.x, y = n.y, z = n.z, w = n.w;

		mat4f m;
		m.set(0, 0, 1.0f - 2.0f * (y * y + z * z));
		m.set(1, 0, 2.0f * (x * y + w * z));
		m.set(2, 0, 2.0f * (x * z - w * y));

		m.set(0, 1, 2.0f * (x * y - w * z));
		m.set(1, 1, 1.0f - 2.0f * (x * x + z * z));
		m.set(2, 1, 2.0f * (y * z + w * x));

		m.set(0, 2, 2.0f * (x * z + w * y));
		m.set(1, 2, 2.0f * (y * z - w * x));
		m.set(2, 2, 1.0f - 2.0f * (x * x + y * y));

		return m;
	}
}
