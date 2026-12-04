#include "PlayerCrouchState.h"
#include "PlayerIdleState.h"
#include "PlayerAttackState.h"
#include "Game/Battle/AttackData.h"
#include <utility>

namespace
{
	//先行入力を受け付けるフレーム数(Idleと同じ)
	constexpr int kBufferFrame = 10;
	//しゃがむ・構えを変えるときのブレンドにかけるフレーム数
	constexpr float kBlendTime = 6.0f;
}

void PlayerCrouchState::Enter()
{
	m_animationController.Play(IsCrouchGuardInput() ? Player::kCrouchGuardAnimName : Player::kCrouchIdleAnimName, true, kBlendTime);
}

void PlayerCrouchState::Update()
{
	//超必殺技
	if (TrySuperAttack())
	{
		return;
	}

	//コマンド技
	if (TryCommandMove())
	{
		return;
	}

	//しゃがみから出す技
	static constexpr std::pair<Button, const char*> kCrouchAttacks[] =
	{
		{ Button::X, "CrouchJab" },		
		{ Button::Y, "CrouchPunch" },	
		{ Button::A, "CrouchKick" },	
		{ Button::B, "LowSweep" },		
	};

	for (const auto& [button, name] : kCrouchAttacks)
	{
		if (IsBufferd(button, kBufferFrame))
		{
			m_player.ChangeState(std::make_unique<PlayerAttackState>(m_player, AttackTable::GetInstance().Get(name)));
			return;
		}
	}

	//下を離したら立つ
	if (!IsDownInput())
	{
		m_player.ChangeState(std::make_unique<PlayerIdleState>(m_player));
		return;
	}

	//ガードの入力でしゃがみガードの構えに変える
	m_animationController.Play(IsCrouchGuardInput() ? Player::kCrouchGuardAnimName : Player::kCrouchIdleAnimName, true, kBlendTime);
}

void PlayerCrouchState::Exit()
{
}
