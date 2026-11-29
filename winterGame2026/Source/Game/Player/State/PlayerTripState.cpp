#include "PlayerTripState.h"
#include "PlayerDownState.h"

namespace
{
	//転ぶアニメーションのブレンドにかけるフレーム数(足をすくわれてすぐ崩れるように短め)
	constexpr float kBlendTime = 4.0f;
	//再生速度(素材は後ろに倒れるまで少し長いので速めにする)
	constexpr float kAnimSpeed = 1.3f;
}

void PlayerTripState::Enter()
{
	m_animationController.Play(Player::kTripAnimName, false, kBlendTime, kAnimSpeed, true);
	//アニメーションの腰の水平移動を打ち消して、その場で倒れるようにする
	m_animationController.RootLocked();
}

void PlayerTripState::Update()
{
	//倒れきったらダウンへ(仰向けで終わるので、ダウンのアニメーションにそのままつながる)
	if (m_animationController.IsEnd())
	{
		m_player.ChangeState(std::make_unique<PlayerDownState>(m_player));
		return;
	}
}

void PlayerTripState::Exit()
{
}
