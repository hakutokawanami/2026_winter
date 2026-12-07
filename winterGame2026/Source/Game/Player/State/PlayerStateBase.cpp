#include "PlayerStateBase.h"
#include"Engine/Input/Button.h"
#include"Engine/Input/InputBuffer.h"
#include"Engine/Input/IInputSource.h"
#include"Engine/Input/CommandInput.h"
#include"PlayerAttackState.h"
#include"PlayerSuperAttackState.h"
#include"Game/Battle/AttackData.h"

PlayerStateBase::PlayerStateBase(Player& player):
	m_player(player),
	m_animationController(player.GetAnimationController()),
	m_battleManager(player.GetBattleManager())
{
}

StickDirection PlayerStateBase::ToScreenDirection(StickDirection direction) const
{
	return m_battleManager->IsOpponentOnRight(m_player.GetPlayerID()) ? direction : Mirror(direction);
}

bool PlayerStateBase::IsBackInput() const
{
	const auto direction = GetStickDirection();
	return direction == ToScreenDirection(StickDirection::left) || 
		direction == ToScreenDirection(StickDirection::downLeft);
}

bool PlayerStateBase::IsGuardInput() const
{
	return IsBackInput();
}

bool PlayerStateBase::IsDownInput() const
{
	//下は左右に関係ないので、ToScreenDirectionを使わずに3つとも見る
	const auto direction = GetStickDirection();
	return direction == StickDirection::down ||
		direction == StickDirection::downLeft ||
		direction == StickDirection::downRight;
}

bool PlayerStateBase::IsCrouchGuardInput() const
{
	//後ろ下は相手の位置で変わる
	return GetStickDirection() == ToScreenDirection(StickDirection::downLeft);
}

bool PlayerStateBase::IsTriggered(Button button)const
{
	if (!m_player.CanControl())
	{
		return false;
	}

	return m_player.GetInput().IsTriggerd(button);
}

StickDirection PlayerStateBase::GetStickDirection()const
{
	if (!m_player.CanControl())
	{
		return StickDirection::neutral;
	}

	return m_player.GetInput().GetStickDirection();
}

bool PlayerStateBase::IsStickDoubleTap(StickDirection dir) const
{
	if (!m_player.CanControl())
	{
		return false;
	}

	return m_player.GetInput().IsStickDoubleTap(dir);
}

bool PlayerStateBase::IsBufferd(const Button button,int frame) const
{
	if (!m_player.CanControl())
	{
		return false;
	}

	return m_player.GetInputBuffer().IsBuffered(button, frame);
}

bool PlayerStateBase::IsCommandInput(std::string_view command, int maxFrame) const
{
	if (!m_player.CanControl())
	{
		return false;
	}

	return m_player.GetCommandInput().IsInput(command, maxFrame);
}

const AttackDef& PlayerStateBase::GetAttack(const std::string& name) const
{
	return m_player.GetAttackTable().Get(name);
}

bool PlayerStateBase::TryCommandMove()
{
	// 技を出すかの処理
	auto tryMove = [&](std::string_view command, int maxFrame, Button button, const char* attack)
		{
			// コマンドとボタンの判定
			if (!IsCommandInput(command, maxFrame) || !IsBufferd(button, kBufferFrame))
			{
				return false;
			}
			// 履歴を消す
			m_player.GetCommandInput().Clear();
			// 技を出す
			m_player.ChangeState(std::make_unique<PlayerAttackState>(m_player, GetAttack(attack)));
			return true;
		};

	// 優先順位を決めて試していく
	if (tryMove("236", 15, Button::Y, "RushPunch")) return true;
	//前+X(3フレーム以内に前が入っていればX単体の技の代わりに出す。ガードされても有利な技)
	if (tryMove("6", 3, Button::X, "Punch")) return true;

	return false;
}

bool PlayerStateBase::TrySuperAttack()
{
	if(!m_player.CanSuperAttack())
	{
		return false;
	}

	//236236の2回分を入れる時間(236+Yの15フレームの倍)
	constexpr int kSuperCommandFrame = 30;

	//どちらで出すかで技を変える
	//・236236+Y … コマンドで出したのでダメージ大
	//・R だけ    … 簡単に出せる代わりにダメージ小
	//(236236+Y は 236+Y の突進より先に見ないと突進が出てしまうので、TryCommandMoveより前に呼ぶこと)
	const char* attackName = nullptr;
	if (IsCommandInput("236236", kSuperCommandFrame) && IsBufferd(Button::Y, kBufferFrame))
	{
		attackName = "SuperCommand";
	}
	else if (IsBufferd(Button::R, kBufferFrame))
	{
		attackName = "Super";
	}
	else
	{
		return false;
	}

	//コマンドの履歴を消す(残っていると、あとで236+Yの突進が暴発する)
	m_player.GetCommandInput().Clear();
	m_player.UseSuperAttack();
	m_player.ChangeState(std::make_unique<PlayerSuperAttackState>(m_player, GetAttack(attackName)));
	return true;
}
