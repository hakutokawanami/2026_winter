#pragma once
#include "PlayerStateBase.h"
#include"Game/Battle/AttackData.h"

class PlayerSuperAttackState : public PlayerStateBase
{
public:
	/// <param name="attack">出す技(Rだけなら"Super"、236236+Yなら"SuperCommand")</param>
	PlayerSuperAttackState(Player& player, const AttackDef& attack);
	void Enter()override;
	void Update()override;
	void Exit()override;

	//攻撃判定が消えるまで無敵状態
	bool IsHittable()const override { return m_frame >= m_attack.data.startUp + m_attack.data.active; }
	bool IsThrowable()const override { return false; }
	bool IsAttacking()const override { return true; }
	bool IsSuperAttacking()const override { return true; }
	bool IsRotationLocked()const override { return true; }
	const AttackData* GetAttackData()const override { return &m_attack.data; }

private:
	const AttackDef& m_attack;
	int m_frame;
	//攻撃を始めるまでの残りフレーム(発動の演出中)
	int m_pauseTimer;
	//移動する方向
	Vector3 m_direction;
};

