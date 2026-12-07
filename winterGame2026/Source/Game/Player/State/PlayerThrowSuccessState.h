#pragma once
#include "PlayerStateBase.h"
#include"Game/Battle/AttackData.h"

class PlayerThrowSuccessState : public PlayerStateBase
{
public:
	/// <param name="isBack">後ろ投げかどうか</param>
	PlayerThrowSuccessState(Player& player, const AttackData& attack, bool isBack);
	void Enter() override;
	void Update() override;
	void Exit() override;

	bool UseRootMotion()const override { return true; }
	bool IsRotationLocked()const override { return true; }
private:
	const AttackData& m_attack;

	int m_frame;
	//後ろ投げかどうか
	bool m_isBack;
};

