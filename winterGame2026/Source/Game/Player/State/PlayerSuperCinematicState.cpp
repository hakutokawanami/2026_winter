#include "PlayerSuperCinematicState.h"
#include "PlayerIdleState.h"
#include "Game/Common/SuperCinematic.h"

namespace
{
	//演出が終わって待機に戻るときのブレンド
	constexpr float kEndBlendTime = 10.0f;
}

void PlayerSuperCinematicState::Enter()
{
	m_frame = 0;
	//2つのアニメは向かい合って作られているので、相手のほうを向いてから始める
	m_player.OpponentRotate();
	//ブレンドすると2人のアニメの動きがずれるので、ブレンドなしで始める
	//(カメラもこの瞬間にパッと切り替わるので、切り替えは目立たない)
	m_animationController.Play(SuperCinematic::kAttackAnimName, false, 0.0f, SuperCinematic::kAnimSpeed, true);
	m_animationController.RootLocked();
}

void PlayerSuperCinematicState::Update()
{
	m_frame++;

	//演出が終わったら待機に戻る
	if (m_frame >= SuperCinematic::kTotalFrame || m_animationController.IsEnd())
	{
		m_player.ChangeState(std::make_unique<PlayerIdleState>(m_player));
		return;
	}
}

void PlayerSuperCinematicState::Exit()
{
}

int PlayerSuperCinematicState::GetSuperCinematicFrame() const
{
	return m_frame < SuperCinematic::kTotalFrame ? m_frame : -1;
}
