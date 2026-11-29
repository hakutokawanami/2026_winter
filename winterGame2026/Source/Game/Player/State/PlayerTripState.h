#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// 足払いなどでその場に転ぶ(終わったらダウンへ)
/// </summary>
class PlayerTripState : public PlayerStateBase
{
public:
	using PlayerStateBase::PlayerStateBase;

	void Enter()override;
	void Update()override;
	void Exit()override;

	//転んでいる間は攻撃も投げも当たらない(吹き飛びと同じ)
	bool IsHittable()const override { return false; }
	bool IsThrowable()const override { return false; }
	//倒れている体が振り回されないように向きを変えない
	bool IsRotationLocked()const override { return true; }
	//その場で転ぶので、アニメーションの移動は位置に反映しない
	bool UseRootMotion()const override { return false; }
};
