#pragma once
#include "PlayerStateBase.h"
#include "Game/Player/Player.h"

struct AttackDef;
class PlayerAttackState : public PlayerStateBase
{
public:
	PlayerAttackState(Player& player, const AttackDef& attack);

	void Enter()override;
	void Update()override;
	void Exit()override;

	bool IsAttacking()const override { return true; }
	bool IsFacingOpponent()const override { return true; }
	//技の無敵が続いている間は、打撃も投げも当たらない(攻撃起き上がりなど)
	bool IsHittable()const override { return !IsInvincible(); }
	bool IsThrowable()const override { return !IsInvincible(); }
	const AttackData* GetAttackData()const override;
private:

	bool CanCombo()const;
	/// <summary>
	/// 技の無敵が続いているか
	/// </summary>
	bool IsInvincible()const;

	//出している技
	const AttackDef& m_attack;
	//経過フレーム
	int m_frame;
	//移動する方向
	Vector3 m_direction;
};

