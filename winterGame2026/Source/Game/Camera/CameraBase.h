#pragma once
#include"Engine/Math/Vector3.h"

class CameraBase
{
public:
	virtual ~CameraBase() = default;

	virtual void Init()abstract;
	virtual void Update()abstract;

	void SetCalculatedPosition(const Vector3& pos) { m_calculatedPosition = pos; }
	void SetCalculatedTarget(const Vector3& target) { m_calculatedTarget = target; }
protected:
	//カメラの位置
	Vector3 m_position = {};
	//カメラのターゲット
	Vector3 m_target = {};
	//計算されたカメラの位置
	Vector3 m_calculatedPosition = {};
	//計算されたカメラのターゲット
	Vector3 m_calculatedTarget = {};
};

