#pragma once
#include"CameraStateBase.h"

class Player;

/// <summary>
/// 超必殺技の演出カメラ
/// </summary>
class CameraSuperState : public CameraStateBase
{
public:
	/// <param name="camera"></param>
	/// <param name="user">超必殺技を出したプレイヤー</param>
	CameraSuperState(BattleCamera& camera, Player* user);

	void Enter()override;
	void Update()override;

	bool IsFinished()const override;
	//入るときも戻るときもパッと切り替える(滑らかに動くと、奥側へ回り込むときに体の中を通るため)
	bool IsCutOnFinish()const override { return true; }

private:
	/// <summary>
	/// 出した人をアップで映す位置と注視点を計算する
	/// </summary>
	void CalculateCloseUp();

	//超必殺技を出したプレイヤー
	Player* m_user;
	//演出が始まってからのフレーム数
	int m_frame;
};
