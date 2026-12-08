#pragma once
#include "Engine/Input/IInputSource.h"
#include<array>
#include<random>
#include"Game/Common/MatchSetting.h"

/// <summary>
/// 難易度ごとに変わるCPUの強さの数字
/// </summary>
struct CpuLevelSetting
{
	//相手の攻撃を見てからガードするまでのフレーム数
	int reactionFrame;
	//相手の攻撃をガードしようとする確率(%)
	int guardRate;
	//ガードの段(立ち・しゃがみ)を間違える確率(%)
	int guardMissRate;
	//投げ抜けしようとする確率(%)
	int throwBreakRate;
	//コンボを最後まで出そうとする確率(%)
	int comboRate;
	//超必殺技を使える状態のとき、使う確率(%)
	int superAttackRate;
	//起き上がり攻撃を選ぶ確率(%)
	int getUpAttackRate;
	//後ろに転がって起きる確率(%)(残りはその場で起きる)
	int getUpRollRate;
};

class Player;
class CpuInputSource : public IInputSource
{
public:
	/// <summary>
	/// CPUは自分の情報を知りたいので自分のプレイヤーの参照を受け取る
	/// </summary>
	/// <param name="self">自分のプレイヤーの参照</param>
	/// <param name="level">難易度</param>
	CpuInputSource(const Player& self, CpuLevel level);
	/// <summary>
	/// 更新
	/// </summary>
	void Update()override;

	bool IsTriggerd(Button button)const override;
	StickDirection GetStickDirection()const override;
	bool IsStickDoubleTap(StickDirection dir)const override;

private:
	/// <summary>
	/// CPUの行動
	/// </summary>
	enum class Action 
	{
		wait,
		forward,
		back,
		guard,
		//しゃがみガードで待つ(相手の技を見ずに下段を読む)
		crouchGuard,
		attack,
		combo,
		//236+Y(突進)のコマンドを入れる
		rushCommand
	};
	/// <summary>
	/// 起き上がり方
	/// </summary>
	enum class GetUpChoice
	{
		//その場で起きる
		normal,
		//後ろに転がる
		rollBack,
		//起き上がり攻撃
		attack
	};
	/// <summary>
	/// ダウン中の入力(起き上がり方に合わせてボタンかレバーを入れる)
	/// </summary>
	void UpdateDown();
	/// <summary>
	/// 次の行動を決める
	/// </summary>
	void Think();
	/// <summary>
	/// 行動を始める
	/// </summary>
	/// <param name="action">行動</param>
	/// <param name="frame">何フレーム続けるか</param>
	void StartAction(Action action,int frame);
	/// <summary>
	/// プレイヤーの向いている方向に応じて入力を反転させる関数
	/// </summary>
	/// <param name="dir"></param>
	/// <returns></returns>
	StickDirection ToScreen(StickDirection dir)const;
	/// <summary>
	/// 0～99の乱数を返す
	/// </summary>
	/// <returns></returns>
	int Random100();

private:
	//自分のプレイヤーの参照
	const Player& m_self;
	//難易度ごとの強さの数字
	const CpuLevelSetting& m_setting;
	//今の行動
	Action m_action;
	//今の行動を続ける残りフレーム
	int m_actionTimer;
	//コンボで連打するボタン
	Button m_attackButton;
	//相手の攻撃に反応してガードするまでの残りフレーム(-1なら反応しない)
	int m_guardReactionTimer;
	//つかまれてから投げ抜けのボタンを押すまでの残りフレーム(-1なら押さない)
	int m_throwBreakTimer;
	//前のフレームに相手が攻撃していたか
	bool m_wasOpponentAttacking;
	//前のフレームに自分がつかまれていたか
	bool m_wasThrown;
	//今のガードで段を読み間違えるか(ガードを始めたときに1回だけ決める)
	bool m_isGuessWrong;
	//前のフレームに自分がダウンしていたか
	bool m_wasDown;
	//今のダウンでの起き上がり方(ダウンした瞬間に1回だけ決める)
	GetUpChoice m_getUp;
	//このフレームの入力
	StickDirection m_stick;
	std::array<bool, static_cast<size_t>(Button::count)>m_triggered;
	StickDirection m_doubleTap;
	//乱数
	std::mt19937 m_random;
};

