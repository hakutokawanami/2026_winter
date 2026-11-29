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
	//コマンド技(236・623の途中でしゃがみになるので、ここでも見る)
	if (TryCommandMove())
	{
		return;
	}

	//しゃがみから出す技(ボタンと技の名前の表)
	static constexpr std::pair<Button, const char*> kCrouchAttacks[] =
	{
		{ Button::X, "CrouchJab" },		//速いパンチ(下段)
		{ Button::Y, "CrouchPunch" },	//踏み込むパンチ(中段)
		{ Button::A, "CrouchKick" },	//前に蹴り出すキック(下段)
		{ Button::B, "LowSweep" },		//足払い(下段・ダウン)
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
	//(Playは同じアニメーションが再生中なら何もしないので、毎フレーム呼んでもよい)
	m_animationController.Play(IsCrouchGuardInput() ? Player::kCrouchGuardAnimName : Player::kCrouchIdleAnimName, true, kBlendTime);
}

void PlayerCrouchState::Exit()
{
}
