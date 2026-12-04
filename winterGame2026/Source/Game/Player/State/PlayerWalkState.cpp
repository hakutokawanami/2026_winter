#include "PlayerWalkState.h"
#include"PlayerIdleState.h"
#include"PlayerCrouchState.h"
#include"PlayerAttackState.h"
#include"PlayerGrabState.h"
#include"Game/Battle/AttackData.h"

namespace
{
	constexpr float kSpeed = 5.0f;
	//先行入力を受け付けるフレーム数(この数以内に押されていたら技を出す)
	constexpr int kBufferFrame = 10;
}

void PlayerWalkState::Enter()
{
}

void PlayerWalkState::Update()
{
	//入力方向と移動方向の表を作る
	static constexpr std::pair<StickDirection, PlayerWalkState::Type>walkTable[] =
	{
		{ StickDirection::right,PlayerWalkState::Type::forward },
		{ StickDirection::left,PlayerWalkState::Type::back },
		//斜め下(1・3)はしゃがみに使うので歩かない
	};

	const StickDirection stick = GetStickDirection();

	for (auto [dir,type] : walkTable)
	{
		//倒されている方向をチェック
		if (stick == ToScreenDirection(dir))
		{
			m_type = type;
			break;
		}
	}

	//毎フレーム向きを更新
	Vector3 toOpponent = m_battleManager->GetOpponentDirection(m_player.GetPlayerID());
	Vector3 side = m_battleManager->GetForwardDirection();

	switch (m_type)
	{
	case Type::forward:
		m_direction = toOpponent;
		m_animationController.Play(Player::kWalkForwardAnimName);
		break;
	case Type::back:
		m_direction = -toOpponent;
		m_animationController.Play(Player::kWalkBackAnimName);
		break;
	}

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

	//攻撃
	if (IsBufferd(Button::Y, kBufferFrame))
	{
		m_player.ChangeState(std::make_unique<PlayerAttackState>(m_player, AttackTable::GetInstance().Get("Jab")));
		return;
	}

	//攻撃
	if (IsBufferd(Button::X, kBufferFrame))
	{
		m_player.ChangeState(std::make_unique<PlayerAttackState>(m_player, AttackTable::GetInstance().Get("Combo01_1")));
		return;
	}

	//攻撃
	if (IsBufferd(Button::A, kBufferFrame))
	{
		m_player.ChangeState(std::make_unique<PlayerAttackState>(m_player, AttackTable::GetInstance().Get("Kick")));
		return;
	}

	//攻撃
	if (IsBufferd(Button::B, kBufferFrame))
	{
		m_player.ChangeState(std::make_unique<PlayerAttackState>(m_player, AttackTable::GetInstance().Get("HeavyKick")));
		return;
	}
	//下(1・2・3)を倒したらしゃがみへ
	if (IsDownInput())
	{
		m_player.ChangeState(std::make_unique<PlayerCrouchState>(m_player));
		return;
	}

	//ニュートラルに入っていたらIdleへ
	if (stick == StickDirection::neutral ||
		stick == StickDirection::up ||
		stick == StickDirection::down  )
	{
		m_player.ChangeState(std::make_unique<PlayerIdleState>(m_player));
		return;
	}
	//移動
	m_player.GetTransform().Translate(m_direction * kSpeed);
}

void PlayerWalkState::Exit()
{
}
