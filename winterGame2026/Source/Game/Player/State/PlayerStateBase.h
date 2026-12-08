#pragma once
#include"Game/Base/StateBase.h"
#include"Engine/Animation/AnimationController.h"
#include"Game/Player/Player.h"
#include"Engine/Input/InputManager.h"
#include"Game/Battle/BattleManager.h"
#include <Engine/Input/StickDirection.h>
#include"Engine/Input/Button.h"
#include<string_view>

struct AttackDef;

class PlayerStateBase : public StateBase
{
public:
	//先行入力を受け付けるフレーム数(この数以内に押されていたら技を出す)
	static constexpr int kBufferFrame = 10;

	PlayerStateBase(Player& player);

	/// <summary>
	/// ガード中かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsGuarding()const { return false; }

	/// <summary>
	/// 攻撃中かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsAttacking()const { return false; }
	/// <summary>
	/// 投げ攻撃中かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsThrowing()const { return false; }

	/// <summary>
	/// 攻撃が当たる状態かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsHittable()const { return true; }
	/// <summary>
	/// 投げられる状態かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsThrowable()const { return true; }

	/// <summary>
	/// 投げられているかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsThrown()const { return false; }
	/// <summary>
	/// ダウンしているかどうか(CPUが起き上がり方を選ぶのに使う)
	/// </summary>
	virtual bool IsDown()const { return false; }
	/// <summary>
	/// ガードブレイク中かどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsGuardBroken()const { return false; }
	/// <summary>
	/// しゃがんでいるかどうか(上段が空振りする・ガードできる段が変わる)
	/// </summary>
	/// <returns></returns>
	virtual bool IsCrouching()const { return false; }
	/// <summary>
	/// 体の向きを固定するかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsFacingOpponent()const { return true; }

	/// <summary>
	/// 体の向きを変えないようにするかどうか
	/// (アニメーションの位置合わせ中など、回転させると体が振り回される時にtrue)
	/// </summary>
	/// <returns></returns>
	virtual bool IsRotationLocked()const { return false; }
	/// <summary>
	/// アニメーションの移動量をプレイヤーの位置に反映するかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool UseRootMotion()const { return false; }
	/// <summary>
	/// 超必殺技を打っているかどうか
	/// </summary>
	/// <returns></returns>
	virtual bool IsSuperAttacking()const { return false; }
	/// <summary>
	/// 超必殺技が当たったあとの演出の何フレーム目か(演出中でなければ-1)
	/// (出した側も当たった側も同じ数字を返す。カメラはこれを見てカットを切り替える)
	/// </summary>
	/// <returns></returns>
	virtual int GetSuperCinematicFrame()const { return -1; }
	/// <summary>
	/// 後ろ投げをしようとしているかどうか(つかみの途中で後ろが入っていたらtrue)
	/// </summary>
	/// <returns></returns>
	virtual bool IsBackThrowing()const { return false; }
	/// <summary>
	/// 今出している技のデータ(技を出していなければnullptr)
	/// (CPUが相手の技の段を見てガードを選ぶのに使う)
	/// </summary>
	/// <returns></returns>
	virtual const AttackData* GetAttackData()const { return nullptr; }

protected:
	/// <summary>
	/// プレイヤーの向いている方向に応じて入力を反転させる関数
	/// </summary>
	/// <param name="direction"></param>
	/// <returns></returns>
	StickDirection ToScreenDirection(StickDirection direction)const;

	/// <summary>
	/// スティックを後ろに倒しているか
	/// </summary>
	/// <returns></returns>
	bool IsBackInput()const;
	/// <summary>
	/// ガードの入力をしているか
	/// </summary>
	/// <returns></returns>
	bool IsGuardInput()const;
	/// <summary>
	/// スティックを下(1・2・3のどれか)に倒しているか
	/// </summary>
	/// <returns></returns>
	bool IsDownInput()const;
	/// <summary>
	/// しゃがみガードの入力(後ろ下)をしているか
	/// </summary>
	/// <returns></returns>
	bool IsCrouchGuardInput()const;

	/// <summary>
	/// ステートから使うIsTriggerd
	/// </summary>
	/// <param name="button"></param>
	/// <returns></returns>
	bool IsTriggered(Button button)const;
	/// <summary>
	/// ステートから使うGetStickDirection
	/// </summary>
	/// <returns></returns>
	StickDirection GetStickDirection()const;
	/// <summary>
	/// ステートから使うIsStickDoubleTap
	/// </summary>
	/// <param name="dir"></param>
	/// <returns></returns>
	bool IsStickDoubleTap(StickDirection dir)const;
	/// <summary>
	/// ステートから使うIsBufferd
	/// </summary>
	/// <param name="button"></param>
	/// <returns></returns>
	bool IsBufferd(Button button, int frame)const;
	/// <summary>
	/// ステートから使うコマンド判定
	/// </summary>
	/// <param name="command"></param>
	/// <param name="maxFrame"></param>
	/// <returns></returns>
	bool IsCommandInput(std::string_view command, int maxFrame)const;
	/// <summary>
	/// 自分のキャラの技を名前で探す
	/// (相手の技を探すときは、相手のPlayerのGetAttackTableを使うこと)
	/// </summary>
	/// <param name="name">技の名前(CSVのname)</param>
	/// <returns></returns>
	const AttackDef& GetAttack(const std::string& name)const;
	/// <summary>
	/// コマンド技の入力をチェックして成立していたら技を出す
	/// </summary>
	/// <returns></returns>
	bool TryCommandMove();
	/// <summary>
	/// 超必殺技の入力をチェックして成立していたら技を出す
	/// </summary>
	/// <returns></returns>
	bool TrySuperAttack();

	Player& m_player;

	AnimationController& m_animationController;

	BattleManager* m_battleManager;
};

