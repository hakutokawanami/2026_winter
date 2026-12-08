#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// 超必殺技を当てたあとの演出(出した側)
/// 2人1組のアニメ(Fury01)を流して、終わったら待機に戻る
/// </summary>
class PlayerSuperCinematicState : public PlayerStateBase
{
public:
	using PlayerStateBase::PlayerStateBase;

	void Enter()override;
	void Update()override;
	void Exit()override;

	//演出中は割り込まれない
	bool IsHittable()const override { return false; }
	bool IsThrowable()const override { return false; }
	//アニメの移動で相手との距離が決まるので、向きは固定してアニメの移動を使う
	bool IsRotationLocked()const override { return true; }
	bool UseRootMotion()const override { return true; }
	int GetSuperCinematicFrame()const override;

private:
	//演出が始まってからのフレーム数
	int m_frame = 0;
};
