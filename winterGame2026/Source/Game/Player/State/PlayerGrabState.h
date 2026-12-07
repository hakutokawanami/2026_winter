#pragma once
#include "PlayerStateBase.h"
#include"Game/Battle/AttackData.h"

class PlayerGrabState : public PlayerStateBase
{
public:
	PlayerGrabState(Player& player, const AttackDef& attack);

	void Enter() override;
	void Update() override;
	void Exit() override;

	bool IsThrowable()const override { return false; }
	bool IsThrowing()const override { return true; }
	bool IsBackThrowing()const override { return m_isBackThrow; }
private:
	const AttackDef& m_attack;
	int m_frame;
	//後ろ投げにするかどうか(つかみの判定が出るまでに後ろが入っていたらtrue)
	bool m_isBackThrow;
};

