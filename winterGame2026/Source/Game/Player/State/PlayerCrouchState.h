#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// しゃがみ(下を倒している間)
/// </summary>
class PlayerCrouchState : public PlayerStateBase
{
public:
	using PlayerStateBase::PlayerStateBase;

	void Enter()override;
	void Update()override;
	void Exit()override;

	bool IsCrouching()const override { return true; }
	//後ろ下を入れているときだけガード(しゃがみガード)
	bool IsGuarding()const override { return IsCrouchGuardInput(); }
	//しゃがんでいる相手は投げられない(投げは上段扱い)
	bool IsThrowable()const override { return false; }
};
