#include "PlayerSuperAttackState.h"
#include "PlayerIdleState.h"
#include "PlayerCrouchState.h"
#include "Game/Battle/HitBoxSet.h"

namespace
{
	//CSV の技の名前
	constexpr const char* kSuperAttackName = "Super";
}

PlayerSuperAttackState::PlayerSuperAttackState(Player& player) :
	PlayerStateBase(player),
	m_attack(AttackTable::GetInstance().Get(kSuperAttackName)),
	m_frame(0)
{
}

void PlayerSuperAttackState::Enter()
{
	//アニメーション再生(攻撃と同じく、アニメの移動は消してその場で出す)
	if (!m_attack.animName.empty())
	{
		m_animationController.Play(m_attack.animName, false, m_attack.blendTime, m_attack.animSpeed);
		m_animationController.RootLocked();
	}
	//攻撃の移動方向を決める
	m_direction = m_battleManager->GetOpponentDirection(m_player.GetPlayerID());

	//TODO:カメラの演出を始めるイベントを出す(BattleManager に PushEvent を作ってから)
	//m_battleManager->PushEvent({ BattleEventType::superStart, m_player.GetPlayerID() });
}

void PlayerSuperAttackState::Update()
{
	const AttackData& data = m_attack.data;
	auto& hitBoxes = m_player.GetHitBoxes();

	//発生フレームになったら攻撃判定を出す
	if (m_frame == data.startUp)
	{
		hitBoxes.StartAttack(m_attack.GetBox(), data, m_battleManager->IssueAttackInstanceID());
	}

	//持続が終わったら攻撃判定を消す
	//(このフレームから IsHittable が true になり、無敵が切れる)
	if (m_frame == data.startUp + data.active)
	{
		hitBoxes.EndAttack();
	}

	//攻撃の移動
	if (m_frame >= m_attack.moveStart && m_frame < m_attack.moveStart + m_attack.moveFrame)
	{
		float speed = m_attack.moveDistance / m_attack.moveFrame;
		m_player.GetTransform().Translate(m_direction * speed);
	}

	++m_frame;

	//硬直が終わったら戻る(普通の攻撃と同じ)
	if (m_frame >= m_attack.GetTotalFrame())
	{
		if (IsDownInput())
		{
			m_player.ChangeState(std::make_unique<PlayerCrouchState>(m_player));
			return;
		}
		m_player.ChangeState(std::make_unique<PlayerIdleState>(m_player));
		return;
	}
}

void PlayerSuperAttackState::Exit()
{
	//途中で別のステートに変わっても、攻撃判定が残らないようにする
	m_player.GetHitBoxes().EndAttack();
}