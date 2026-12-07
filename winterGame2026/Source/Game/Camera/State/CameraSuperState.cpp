#include "CameraSuperState.h"
#include"Game/Camera/BattleCamera.h"
#include"Game/Battle/BattleManager.h"
#include"Game/Common/SuperAttackSetting.h"
#include"Game/Player/Player.h"
#include<algorithm>
#include<cmath>

namespace
{
	//演出の長さ(寄っている時間。このあと通常のカメラにパッと戻る)
	//(戻ったあとも少しの間は動きが止まっていて、それから攻撃が動き出す)
	constexpr int kDuration = SuperAttackSetting::kCloseUpFrame;
	//注視点の高さ(胸から顔のあたり)
	constexpr float kTargetHeight = 300.0f;

	//カメラの置き方(最初 → 最後。パッと切り替えたあと、この間を少しずつ動く)
	//出した人からの距離(だんだん寄る)
	//(最初の値は、前の「前に300・横に-200」と同じ位置になるようにしている)
	constexpr float kStartDistance = 360.0f;
	constexpr float kEndDistance = 270.0f;
	//正面からの角度(ラジアン。マイナスで体の同じ側。だんだん正面に回り込む)
	constexpr float kStartAngle = -0.60f;	//約-34°
	constexpr float kEndAngle = -0.35f;		//約-20°
	//カメラの高さ(少しずつ上がって、見上げる角度がゆるくなる)
	constexpr float kStartHeight = 200.0f;
	constexpr float kEndHeight = 230.0f;

	/// <summary>
	/// 最初は速く、だんだんゆっくりになる(0→1)
	/// </summary>
	float EaseOutCubic(float t)
	{
		const float r = 1.0f - t;
		return 1.0f - r * r * r;
	}
}

CameraSuperState::CameraSuperState(BattleCamera& camera, Player* user) :
	CameraStateBase(camera),
	m_user(user),
	m_frame(0)
{
}

void CameraSuperState::Enter()
{
	m_frame = 0;
	//最初の置き方を計算して、その位置にパッと置く(補間しないので一瞬で切り替わる)
	CalculateCloseUp();
}

void CameraSuperState::Update()
{
	m_frame++;
	CalculateCloseUp();
}

void CameraSuperState::CalculateCloseUp()
{
	//演出の進み具合(0→1)に強弱をつける(パッと切り替えた直後にグッと寄って、だんだんゆっくり止まる)
	const float t = std::clamp(static_cast<float>(m_frame) / kDuration, 0.0f, 1.0f);
	const float e = EaseOutCubic(t);

	//今のフレームの置き方
	const float distance = std::lerp(kStartDistance, kEndDistance, e);
	const float angle = std::lerp(kStartAngle, kEndAngle, e);
	const float height = std::lerp(kStartHeight, kEndHeight, e);

	const Vector3 pos = m_user->GetTransform().GetPosition();
	//出した人の正面(相手のいる方向)
	const Vector3 forward = m_user->GetBattleManager()->GetOpponentDirection(m_user->GetPlayerID());
	//出した人の体を基準にした横(左右どちらにいても、体の同じ側から映る)
	const Vector3 side = forward.Cross(Vector3::Up()).Normalized();
	//正面からangleだけ横に回した向き
	const Vector3 dir = forward * std::cos(angle) + side * std::sin(angle);

	m_camera.SetCalculatedTarget(pos + Vector3::Up() * kTargetHeight);
	m_camera.SetCalculatedPosition(pos + dir * distance + Vector3::Up() * height);
	//自分で滑らかに動かしているので、Lerpで追いかけずにそのまま置く
	m_camera.SetCameraPositionAndTarget();
}

bool CameraSuperState::IsFinished() const
{
	return m_frame >= kDuration;
}
