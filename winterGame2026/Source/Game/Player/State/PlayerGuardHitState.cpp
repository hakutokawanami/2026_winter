#include "PlayerGuardHitState.h"
#include"PlayerIdleState.h"
#include"PlayerCrouchState.h"

namespace
{
	//アニメーションのブレンドにかけるフレーム数
	constexpr float kGuardHitBlendTime = 10.0f;
	//ガードで押されるフレーム数
	constexpr int kKnockbackFrame = 8;
}

PlayerGuardHitState::PlayerGuardHitState(Player& player, const AttackData& attack, bool isCrouch):
	PlayerStateBase(player),
	m_attack(attack),
	m_frame(0),
	m_knockbackDir({}),
	m_isCrouch(isCrouch)
{
}

void PlayerGuardHitState::Enter()
{
	//立ちガードとしゃがみガードでアニメーションを変える
	const wchar_t* anim = m_isCrouch ? Player::kCrouchGuardHitAnimName : Player::kGuardHitAnimName;
	m_animationController.Play(anim, false, kGuardHitBlendTime, 0.5f, true);
	//のけぞり時間ぴったりでアニメが終わる速さにする
	if (m_attack.guardStun > 0)
	{
		m_animationController.SetSpeed(m_animationController.GetTotalTime() / m_attack.guardStun);
	}
	//相手と反対方向に吹き飛ぶ
	m_knockbackDir = -m_battleManager->GetOpponentDirection(m_player.GetPlayerID());
}

void PlayerGuardHitState::Update()
{
	m_frame++;

	//最初の数フレームだけ、だんだん遅くしながら押される(強い技ほど大きく押す)
	if (m_frame <= kKnockbackFrame)
	{
		const float rate = 1.0f - static_cast<float>(m_frame - 1) / kKnockbackFrame;
		//最初の速さ(rateの合計は(kKnockbackFrame+1)/2なので、合計でちょうどguardKnockbackだけ下がる)
		const float startSpeed = m_attack.guardKnockback * 2.0f / (kKnockbackFrame + 1);
		m_player.GetTransform().Translate(m_knockbackDir * (startSpeed * rate));
	}

	if(m_frame >= m_attack.guardStun)
	{
		//しゃがみガードならしゃがみに戻す(下を離していれば次のフレームで立つ)
		if (m_isCrouch)
		{
			m_player.ChangeState(std::make_unique<PlayerCrouchState>(m_player));
			return;
		}
		m_player.ChangeState(std::make_unique<PlayerIdleState>(m_player));
		return;
	}
}

void PlayerGuardHitState::Exit()
{
}
