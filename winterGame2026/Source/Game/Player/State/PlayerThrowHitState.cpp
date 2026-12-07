#include "PlayerThrowHitState.h"
#include"PlayerIdleState.h"
#include"PlayerGetUpState.h"
#include"PlayerDeadState.h"
#include"PlayerDownState.h"

namespace
{
	//アニメーションのブレンドにかけるフレーム数
	constexpr float kThrowBlendTime = 10.0f;
	//投げられてからボタンで投げ抜けできるフレーム数
	constexpr int kThrowBreakFrame = 15;

	/// <summary>
	/// 投げた側(相手)のキャラの技の表を取得する
	/// </summary>
	const AttackTable& GetThrowerTable(const Player& player)
	{
		return player.GetBattleManager()->GetOpponentPlayer(player.GetPlayerID())->GetAttackTable();
	}
}

PlayerThrowHitState::PlayerThrowHitState(Player& player, const AttackData& attack, bool isBack):
	PlayerStateBase(player),
	//後ろ投げはアニメの長さが違うので、ダメージやダメージを受けるフレームは"BackGrab"の行を使う
	//(ダメージは投げた側のキャラの数字で決まるので、自分ではなく相手の技の表を見る)
	m_attack(isBack ? GetThrowerTable(player).Get("BackGrab").data : attack),
	m_frame(0),
	m_isBack(isBack),
	m_takeDamageFrame(GetThrowerTable(player).Get(isBack ? "BackGrab" : "Grab").takeDamageFrame)
{
}

void PlayerThrowHitState::Enter()
{
	const wchar_t* animName = m_isBack ? Player::kBackThrownAnimName : Player::kThrownAnimName;
	m_animationController.Play(animName, false, kThrowBlendTime);
	m_animationController.RootLocked();
}

void PlayerThrowHitState::Update()
{
	m_frame++;

	//投げられ始めにX(パンチ)かA(キック)を押したら投げ抜け
	//(投げはXとAで出すので、どちらで抜けてもいいようにする。投げられる前に押したボタンは数えない)
	if (m_frame <= kThrowBreakFrame)
	{
		if (IsBufferd(Button::X, m_frame) || IsBufferd(Button::A, m_frame))
		{
			Player* thrower = m_battleManager->GetOpponentPlayer(m_player.GetPlayerID());
			thrower->OnThrowBreak(true);
			m_player.OnThrowBreak(false);
			return;
		}
	}

	if (m_frame == m_takeDamageFrame)
	{
		m_player.TakeDamage(m_attack);
	}

	if (m_player.GetHp() > 0)
	{
		if (m_animationController.IsEnd())
		{
			m_player.ChangeState(std::make_unique<PlayerDownState>(m_player));
		}
	}
}

void PlayerThrowHitState::Exit()
{
}
