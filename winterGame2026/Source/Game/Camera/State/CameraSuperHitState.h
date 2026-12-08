#pragma once
#include"CameraStateBase.h"
#include"Engine/Math/Vector3.h"

class Player;

/// <summary>
/// 超必殺技が当たったあとの演出カメラ
/// (攻撃が当たるたびにカメラをパッと切り替える。切り替えの間はゆっくり動かす)
/// </summary>
class CameraSuperHitState : public CameraStateBase
{
public:
	/// <param name="camera"></param>
	/// <param name="attacker">超必殺技を当てたプレイヤー</param>
	/// <param name="victim">超必殺技を受けたプレイヤー</param>
	CameraSuperHitState(BattleCamera& camera, Player* attacker, Player* victim);

	void Enter()override;
	void Update()override;

	bool IsFinished()const override;
	//終わったら通常のカメラにパッと戻す
	bool IsCutOnFinish()const override { return true; }

private:
	/// <summary>
	/// 今のフレームのカメラの位置と注視点を計算する
	/// </summary>
	void CalculateShot();

	//超必殺技を当てたプレイヤー(このプレイヤーの演出のフレームに合わせてカットを切り替える)
	Player* m_attacker;
	//超必殺技を受けたプレイヤー
	Player* m_victim;
	//演出が始まったときの、出した側から見た正面(カメラの角度の基準。演出中は変えない)
	Vector3 m_forward;
};
