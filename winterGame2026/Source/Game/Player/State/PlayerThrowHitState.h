#pragma once
#include "PlayerStateBase.h"
#include"Game/Battle/AttackData.h"

class PlayerThrowHitState : public PlayerStateBase
{
public:
	/// <param name="isBack">後ろ投げかどうか</param>
	PlayerThrowHitState(Player& player, const AttackData& attack, bool isBack);
	void Enter() override;
	void Update() override;
	void Exit() override;

	bool IsThrowable()const override { return false; }
	bool IsThrown()const override { return true; }
	bool IsFacingOpponent()const override { return false; }
	bool UseRootMotion()const override { return true; }
	bool IsRotationLocked()const override{ return true; }
private:
	const AttackData& m_attack;

	int m_frame;
	//後ろ投げかどうか
	bool m_isBack;
	//ダメージを受けるフレーム(普通の投げは"Grab"、後ろ投げは"BackGrab"の行のtakeDamageFrame)
	int m_takeDamageFrame;
};

