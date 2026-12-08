#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// 超必殺技を受けたあとの演出(当たった側)
/// 2人1組のアニメ(Hit_Fury01)を流して、当たるたびにダメージを受ける
/// 終わったらダウンする
/// </summary>
class PlayerSuperVictimState : public PlayerStateBase
{
public:
	/// <param name="player"></param>
	/// <param name="totalDamage">演出全体で受けるダメージ(超必殺技のダメージ)</param>
	PlayerSuperVictimState(Player& player, int totalDamage);

	void Enter()override;
	void Update()override;
	void Exit()override;

	//演出中は割り込まれない
	bool IsHittable()const override { return false; }
	bool IsThrowable()const override { return false; }
	//吹き飛ばされるので、相手のほうに向き直さない
	bool IsFacingOpponent()const override { return false; }
	bool IsRotationLocked()const override { return true; }
	bool UseRootMotion()const override { return true; }
	int GetSuperCinematicFrame()const override;

private:
	/// <summary>
	/// 1回分のダメージを受ける
	/// </summary>
	void TakeHitDamage();

	//演出全体で受けるダメージ
	int m_totalDamage;
	//ここまでに受けたダメージ
	int m_takenDamage;
	//次に当たるのが何発目か
	size_t m_hitIndex;
	//演出が始まってからのフレーム数
	int m_frame;
};
