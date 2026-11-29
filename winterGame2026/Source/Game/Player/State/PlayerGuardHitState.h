#pragma once
#include "PlayerStateBase.h"
#include"Game/Battle/AttackData.h"

class PlayerGuardHitState : public PlayerStateBase
{
public:
	/// <param name="isCrouch">しゃがみガードかどうか</param>
	PlayerGuardHitState(Player& player, const AttackData& attack, bool isCrouch);

	void Enter()override;
	void Update()override;
	void Exit()override;

	//ガード硬直中に来た攻撃は自動でガードする(ただし段が合わなければ当たる)
	bool IsGuarding()const override { return true; }
	//ガードしたときの構え(立ちガードの硬直中に下段が来たら当たるようにする)
	bool IsCrouching()const override { return m_isCrouch; }

private:
	//受けた技の性能
	AttackData m_attack;
	//経過フレーム
	int m_frame;
	//吹き飛ぶ方向
	Vector3 m_knockbackDir;
	//しゃがみガードかどうか
	bool m_isCrouch;
};

