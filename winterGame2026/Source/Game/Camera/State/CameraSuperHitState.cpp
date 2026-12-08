#include "CameraSuperHitState.h"
#include"Game/Camera/BattleCamera.h"
#include"Game/Battle/BattleManager.h"
#include"Game/Common/SuperCinematic.h"
#include"Game/Player/Player.h"
#include<algorithm>
#include<cmath>
#include<iterator>

namespace
{
	/// <summary>
	/// 最初は速く、だんだんゆっくりになる(0→1)
	/// </summary>
	float EaseOutCubic(float t)
	{
		const float r = 1.0f - t;
		return 1.0f - r * r * r;
	}
}

CameraSuperHitState::CameraSuperHitState(BattleCamera& camera, Player* attacker, Player* victim) :
	CameraStateBase(camera),
	m_attacker(attacker),
	m_victim(victim),
	m_forward({})
{
}

void CameraSuperHitState::Enter()
{
	//演出の間、2人は大きく動くので、角度の基準は始めの向きで固定する
	//(毎フレーム2人の位置から計算すると、吹き飛んだときにカメラがぐるっと回ってしまう)
	m_forward = m_victim->GetTransform().GetPosition() - m_attacker->GetTransform().GetPosition();
	m_forward.y = 0.0f;
	m_forward.Normalize();

	//最初のカットの位置にパッと置く
	CalculateShot();
}

void CameraSuperHitState::Update()
{
	if (IsFinished())
	{
		return;
	}
	CalculateShot();
}

void CameraSuperHitState::CalculateShot()
{
	using namespace SuperCinematic;

	//プレイヤーの演出のフレームを見る(カメラで数えると、止めたときなどにずれるため)
	const int frame = (std::max)(m_attacker->GetSuperCinematicFrame(), 0);

	//今のカットを探す(startFrameが今のフレーム以下の、一番後ろのカット)
	constexpr int kCutCount = static_cast<int>(std::size(kCuts));
	int index = 0;
	while (index + 1 < kCutCount && kCuts[index + 1].startFrame <= frame)
	{
		index++;
	}
	const Cut& cut = kCuts[index];
	//このカットが終わるフレーム(次のカットの始まり。最後のカットは演出の終わり)
	const int endFrame = (index + 1 < kCutCount) ? kCuts[index + 1].startFrame : kTotalFrame;

	//カットの中の進み具合(0→1)。切り替わった直後にグッと動いて、だんだんゆっくり止まる
	const float t = std::clamp(static_cast<float>(frame - cut.startFrame) / static_cast<float>(endFrame - cut.startFrame), 0.0f, 1.0f);
	const float e = EaseOutCubic(t);
	const float distance = std::lerp(cut.from.distance, cut.to.distance, e);
	const float angle = std::lerp(cut.from.angle, cut.to.angle, e);
	const float height = std::lerp(cut.from.height, cut.to.height, e);
	const float targetHeight = std::lerp(cut.from.targetHeight, cut.to.targetHeight, e);

	//映すものの位置(高さは床にそろえる)
	const Vector3 attackerPos = m_attacker->GetTransform().GetPosition();
	const Vector3 victimPos = m_victim->GetTransform().GetPosition();
	Vector3 pos = attackerPos;
	if (cut.subject == Subject::victim)
	{
		pos = victimPos;
	}
	else if (cut.subject == Subject::center)
	{
		pos = (attackerPos + victimPos) * 0.5f;
	}
	pos.y = 0.0f;

	//正面からangleだけ横に回した向き
	const Vector3 side = m_forward.Cross(Vector3::Up()).Normalized();
	const Vector3 dir = m_forward * std::cos(angle) + side * std::sin(angle);

	m_camera.SetCalculatedTarget(pos + Vector3::Up() * targetHeight);
	m_camera.SetCalculatedPosition(pos + dir * distance + Vector3::Up() * height);
	//自分で動かしているので、Lerpで追いかけずにそのまま置く(カットの切り替えもパッと変わる)
	m_camera.SetCameraPositionAndTarget();
}

bool CameraSuperHitState::IsFinished() const
{
	return m_attacker->GetSuperCinematicFrame() < 0;
}
