#include "PlayerSuperAttackState.h"
#include "PlayerIdleState.h"
#include "PlayerCrouchState.h"
#include "Game/Battle/HitBoxSet.h"
#include "Game/Common/SuperAttackSetting.h"

PlayerSuperAttackState::PlayerSuperAttackState(Player& player, const AttackDef& attack) :
	PlayerStateBase(player),
	m_attack(attack),
	m_frame(0),
	m_pauseTimer(SuperAttackSetting::kPauseFrame),
	m_direction({})
{
}

void PlayerSuperAttackState::Enter()
{
	//アニメーション再生(攻撃と同じく、アニメの移動は消してその場で出す)
	if (!m_attack.animName.empty())
	{
		m_animationController.Play(m_attack.animName, false, m_attack.blendTime, m_attack.animSpeed);
		m_animationController.RootLocked();
		//発動の演出中はアニメを止めて、構えた形で待つ
		//(ブレンドは速さに関係なく進むので、最初のポーズに移ってから止まる)
		m_animationController.SetSpeed(0.0f);
	}
	//攻撃の移動方向を決める
	m_direction = m_battleManager->GetOpponentDirection(m_player.GetPlayerID());

	//相手の動きを止める(発動の演出)
	m_battleManager->StartSuperPause(m_player.GetPlayerID(), SuperAttackSetting::kPauseFrame);

	//カメラの演出を始めるイベントを出す(GameSceneがこれを見てカメラを切り替える)
	m_battleManager->PushEvent({ .type = BattleManager::BattleEventType::superStart, .player = m_player.GetPlayerID() });
}

void PlayerSuperAttackState::Update()
{
	//発動の演出中は待つ(攻撃のフレームを進めないので、無敵も続く)
	if (m_pauseTimer > 0)
	{
		m_pauseTimer--;
		if (m_pauseTimer == 0)
		{
			//演出が終わったらアニメを動かし始める
			m_animationController.SetSpeed(m_attack.animSpeed);
		}
		return;
	}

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