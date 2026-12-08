#pragma once
#include"Game/Base/GameObject.h"
#include"Game/Common/PlayerID.h"
#include"Game/Common/MatchSetting.h"
#include"Game/Battle/AttackLevel.h"
#include<string>
#include<memory>

class PlayerStateBase;
class AnimationController;
class BattleManager;
class HitBoxSet;
class InputBuffer;
struct AttackData;
class AttackTable;
class IInputSource;
class CommandInput;
class Player : public GameObject
{
public:
	//最大HP
	static constexpr int kMaxHp = 1000;
//	static constexpr int kMaxHp = 100;
	//ガードブレイク(ガード耐久)を使うか
	//(段の読み合いでガードを崩すので、今は使わない。BattleUIのゲージ表示もこれを見る)
	static constexpr bool kUseGuardBreak = false;

	//アニメーション名たち
	static constexpr const wchar_t* kIdleAnimName = L"Armature|Idle";
	//しゃがみアニメーション
	static constexpr const wchar_t* kCrouchIdleAnimName = L"Armature|CrouchIdle";
	static constexpr const wchar_t* kCrouchGuardAnimName = L"Armature|CrouchGuard";
	static constexpr const wchar_t* kCrouchGuardHitAnimName = L"Armature|CrouchGuardHit";
	//しゃがみ攻撃アニメーション
	static constexpr const wchar_t* kCrouchPunch01AnimName = L"Armature|CrouchPunch01";
	static constexpr const wchar_t* kCrouchPunch02AnimName = L"Armature|CrouchPunch02";
	static constexpr const wchar_t* kCrouchKick01AnimName = L"Armature|CrouchKick01";
	static constexpr const wchar_t* kCrouchKick02AnimName = L"Armature|CrouchKick02";
	//歩きアニメーション
	static constexpr const wchar_t* kWalkForwardAnimName = L"Armature|WalkForward";
	static constexpr const wchar_t* kWalkBackAnimName = L"Armature|WalkBack";
	static constexpr const wchar_t* kWalkSideInAnimName = L"Armature|WalkSideIn";
	static constexpr const wchar_t* kWalkSideOutAnimName = L"Armature|WalkSideOut";
	//ステップアニメーション
	static constexpr const wchar_t* kStepForwardAnimName = L"Armature|StepForward";
	static constexpr const wchar_t* kStepBackAnimName = L"Armature|StepBack";
	static constexpr const wchar_t* kStepSideInAnimName = L"Armature|StepSideIn";
	static constexpr const wchar_t* kStepSideOutAnimName = L"Armature|StepSideOut";
	//攻撃アニメーション
	static constexpr const wchar_t* kJabAnimName = L"Armature|Jab";
	static constexpr const wchar_t* kLungeJabAnimName = L"Armature|LungeJab";
	static constexpr const wchar_t* kRuchPunchAnimName = L"Armature|RushPunch";
	static constexpr const wchar_t* kPunchAnimName = L"Armature|FS_Punch";
	static constexpr const wchar_t* kKickAnimName = L"Armature|FS_Kick";
	static constexpr const wchar_t* kHeavyKickAnimName = L"Armature|KickHeavy";
	//コンボアニメーション
	static constexpr const wchar_t* kCombo01_1Name = L"Armature|Combo01_1";
	static constexpr const wchar_t* kCombo01_2Name = L"Armature|Combo01_2";
	static constexpr const wchar_t* kCombo01_3Name = L"Armature|Combo01_3";
	//ヒットアニメーション
	static constexpr const wchar_t* kHitHeadLightAnimName = L"Armature|HitHeadLight";
	static constexpr const wchar_t* kHitHeadHeavyAnimName = L"Armature|HitHeadHeavy";
	//ガードブレイクアニメーション(弾かれる→ふらふらする)
	static constexpr const wchar_t* kGuardBreakAnimName = L"Armature|GuardBreak";
	static constexpr const wchar_t* kStunAnimName = L"Armature|Stun";
	//ガードヒットアニメーション
	static constexpr const wchar_t* kGuardHitAnimName = L"Armature|GuardHit";
	//つかみアニメーション
	static constexpr const wchar_t* kGrabAnimName = L"Armature|Grab";
	//投げアニメーション
//	static constexpr const wchar_t* kThrowAnimName = L"Armature|Throw";
//	static constexpr const wchar_t* kThrownAnimName = L"Armature|Thrown";

	//投げアニメーション
	static constexpr const wchar_t* kThrowAnimName = L"Armature|Throw03";
	static constexpr const wchar_t* kThrownAnimName = L"Armature|Thrown03";
	static constexpr const wchar_t* kBackThrowAnimName = L"Armature|Throw04";
	static constexpr const wchar_t* kBackThrownAnimName = L"Armature|Thrown04";

	//投げぬけアニメーション
	static constexpr const wchar_t* kThrowBreakAttackerAnimName = L"Armature|ThrowBreakAttacker";
	static constexpr const wchar_t* kThrowBreakDefenderAnimName = L"Armature|ThrowBreakDefender";
	//起き上がりアニメーション
//	static constexpr const wchar_t* kGettingUpAnimName = L"Armature|GetUp";
	static constexpr const wchar_t* kGettingUpAnimName = L"Armature|GetUpFaceUp";
	static constexpr const wchar_t* kGettingUpRollBackAnimName = L"Armature|GetUpRollBack";
	static constexpr const wchar_t* kGettingUpAttackAnimName = L"Armature|GetUpSpring";

	//死亡アニメーション
	static constexpr const wchar_t* kDeadAnimName = L"Armature|Death";
	//ダウンアニメーション
	static constexpr const wchar_t* kDownAnimName = L"Armature|DownFaceUp";
	//吹き飛びアニメーション
	static constexpr const wchar_t* kKnockbackAnimName = L"Armature|KnockDown";
	//転倒アニメーション(足払いなどでその場で後ろに倒れる)
	static constexpr const wchar_t* kTripAnimName = L"Armature|Trip";

public:
	Player(PlayerID id,CharacterID characterID, int modelHandle, BattleManager* battleManager);
	~Player();

	void Init()override;
	void End()override;
	void Update()override;
	/// <summary>
	/// 入力だけ更新する(ヒットストップや超必殺技の演出で止まっている間も、押したボタンを先行入力に残すため)
	/// </summary>
	void UpdateInput();
	void Draw()override;

	/// <summary>
	/// 状態を変える
	/// </summary>
	/// <param name="newState">次のステート</param>
	void ChangeState(std::unique_ptr<PlayerStateBase>newState);

	/// <summary>
	/// 相手のプレイヤーの方向を向く
	/// </summary>
	void OpponentRotate();

	/// <summary>
	/// 少しずつ相手のプレイヤーの方向を向く
	/// </summary>
	void OpponentRotateSmooth();

	/// <summary>
	/// Dxライブラリにトランスフォームを適用する
	/// </summary>
	void ApplyDxLibMatrix();

	/// <summary>
	/// プレイヤーIDを取得する関数
	/// </summary>
	/// <returns></returns>
	const PlayerID GetPlayerID()const { return m_playerID; }
	/// <summary>
	/// キャラの種類を取得する
	/// </summary>
	/// <returns></returns>
	CharacterID GetCharacterID()const { return m_characterID; }
	/// <summary>
	/// 自分のキャラの技の表を取得する
	/// </summary>
	/// <returns></returns>
	const AttackTable& GetAttackTable()const;

	/// <summary>
	/// ステートからバトルマネージャーを使うときに取得するための関数
	/// </summary>
	/// <returns></returns>
	BattleManager* GetBattleManager()const { return m_battleManager; }

	/// <summary>
	/// ステートからアニメーションコントローラーを使うときに取得するための関数
	/// </summary>
	/// <returns></returns>
	AnimationController& GetAnimationController()const { return *m_animationController; }

	/// <summary>
	/// 当たり判定を取得する関数
	/// </summary>
	/// <returns></returns>
	HitBoxSet& GetHitBoxes()const { return *m_hitBoxes; }

	/// <summary>
	/// モデルハンドルを取得する関数
	/// </summary>
	/// <returns></returns>
	int GetModelHandle()const { return m_modelHandle; }

	/// <summary>
	/// 攻撃を受けたときの処理
	/// </summary>
	/// <param name="attack">受けた技の性能</param>
	/// <returns>カメラを揺らすかどうか</returns>
	bool OnHit(const AttackData& attack);
	/// <summary>
	/// 体力を取得する
	/// </summary>
	/// <returns></returns>
	int GetHp()const { return m_hp; }
	/// <summary>
	/// 体力がゼロになったかどうか
	/// </summary>
	/// <returns></returns>
	bool IsDead()const { return m_hp <= 0; }

	/// <summary>
	/// 攻撃を食らう状態かどうか
	/// </summary>
	/// <returns></returns>
	bool IsHittable()const;

	/// <summary>
	/// 投げられる状態かどうか
	/// </summary>
	/// <returns></returns>
	bool IsThrowable()const;
	/// <summary>
	/// しゃがんでいるかどうか
	/// </summary>
	/// <returns></returns>
	bool IsCrouching()const;
	/// <summary>
	/// 今の構え(立ち・しゃがみ)で、この段の攻撃をガードできるか
	/// </summary>
	/// <param name="level">攻撃の段</param>
	/// <returns></returns>
	bool CanGuard(AttackLevel level)const;
	/// <summary>
	/// 投げられる処理
	/// </summary>
	/// <param name="attack"></param>
	/// <param name="isBack">後ろ投げかどうか</param>
	void OnThrowHit(const AttackData& attack, bool isBack);
	/// <summary>
	/// 投げる処理
	/// </summary>
	/// <param name="attack"></param>
	/// <param name="isBack">後ろ投げかどうか</param>
	void OnThrowSuccess(const AttackData& attack, bool isBack);
	/// <summary>
	/// 超必殺技を当てた処理(当てたあとの演出に入る)
	/// </summary>
	void OnSuperHitSuccess();
	/// <summary>
	/// 超必殺技を受けた処理(受けたあとの演出に入る)
	/// </summary>
	/// <param name="attack">受けた超必殺技(演出の中で、このダメージを分けて受ける)</param>
	void OnSuperHit(const AttackData& attack);
	/// <summary>
	/// 超必殺技が当たったあとの演出の何フレーム目か(演出中でなければ-1)
	/// </summary>
	int GetSuperCinematicFrame()const;
	/// <summary>
	/// 超必殺技が当たったあとの演出中かどうか
	/// </summary>
	bool IsSuperCinematic()const { return GetSuperCinematicFrame() >= 0; }
	/// <summary>
	/// 後ろ投げをしようとしているかどうか
	/// </summary>
	/// <returns></returns>
	bool IsBackThrowing()const;
	/// <summary>
	/// 今出している技のデータ(技を出していなければnullptr)
	/// </summary>
	/// <returns></returns>
	const AttackData* GetAttackData()const;
	/// <summary>
	/// 投げぬけ
	/// </summary>
	void OnThrowBreak(bool attacker);
	/// <summary>
	/// 投げられているかどうか
	/// </summary>
	/// <returns></returns>
	bool IsThrown()const;
	/// <summary>
	/// ダウンしているかどうか
	/// </summary>
	bool IsDown()const;
	/// <summary>
	/// ダメージを受ける関数
	/// </summary>
	/// <param name="attack"></param>
	void TakeDamage(const AttackData& attack);
	/// <summary>
	/// 体力を減らす(最低でもminHpは残す)
	/// (超必殺技の演出で、途中の当たりではKOにしないために使う)
	/// </summary>
	/// <param name="damage">減らす量</param>
	/// <param name="minHp">これより下には減らさない</param>
	void ReduceHp(int damage, int minHp);
	/// <summary>
	/// ラウンド開始時の処理
	/// </summary>
	void RoundReset();
	/// <summary>
	/// 操作していいかをセットする
	/// </summary>
	/// <param name="canControl"></param>
	void SetCanControl(bool canControl) { m_canControl = canControl; }
	/// <summary>
	/// 操作していいかどうか
	/// </summary>
	/// <returns></returns>
	bool CanControl() const { return m_canControl; }
	/// <summary>
	/// インプットバッファを取得する
	/// </summary>
	/// <returns></returns>
	InputBuffer& GetInputBuffer()const { return *m_InputBuffer; }
	/// <summary>
	/// Pad操作かCPU操作かセットする
	/// </summary>
	/// <param name="input"></param>
	void SetInputSource(std::unique_ptr<IInputSource> input);
	/// <summary>
	/// 入力を取得する
	/// </summary>
	/// <returns></returns>
	const IInputSource& GetInput()const { return *m_input; }
	/// <summary>
	/// 攻撃中かどうか
	/// </summary>
	/// <returns></returns>
	bool IsAttacking()const;
	/// <summary>
	/// 超必殺技を打っているかどうか
	/// </summary>
	bool IsSuperAttacking()const;
	/// <summary>
	/// 投げ攻撃中かどうか
	/// </summary>
	/// <returns></returns>
	bool IsThrowing()const;

	/// <summary>
	/// 押し出しをするかチェック
	/// </summary>
	void CheckCanPush();

	/// <summary>
	/// コマンド入力の履歴を取得する
	/// </summary>
	/// <returns></returns>
	CommandInput& GetCommandInput()const { return *m_commandInput; }

	/// <summary>
	/// 超必殺技が出せるかどうかを取得する
	/// </summary>
	/// <returns></returns>
	bool CanSuperAttack()const;
	/// <summary>
	/// 超必殺技を使った
	/// </summary>
	void UseSuperAttack() { m_isSuperAttackUsed = true; }

	/// <summary>
	/// ガード耐久を取得する
	/// </summary>
	float GetGuardHp()const { return m_guardHp; }
	/// <summary>
	/// ガード耐久の残りの割合を取得する(0.0～1.0)
	/// </summary>
	float GetGuardRate()const;
	/// <summary>
	/// ガード耐久を最大まで戻す(ガードブレイクが終わったとき・ラウンド開始時)
	/// </summary>
	void ResetGuardHp();

private:
	///モデルハンドル
	int m_modelHandle;
	//プレイヤー識別子
	PlayerID m_playerID;
	//モデル識別子
	CharacterID m_characterID;
	//アニメーションコントローラー
	std::unique_ptr<AnimationController>m_animationController;
	//バトルマネージャー
	BattleManager* m_battleManager;
	//状態
	std::unique_ptr<PlayerStateBase>m_state;
	//当たり判定
	std::unique_ptr<HitBoxSet>m_hitBoxes;
	//体力
	int m_hp;
	//操作していいかどうか
	bool m_canControl;
	//ボタンの先行入力
	std::unique_ptr<InputBuffer>m_InputBuffer;
	//入力
	std::unique_ptr<IInputSource>m_input;
	//前回のアニメーションの移動量
	Vector3 m_prevRootMotion;
	//アニメーション移動中の方向を保存する
	Vector3 m_rootMotionDirection;
	//コマンド入力の履歴
	std::unique_ptr<CommandInput>m_commandInput;
	//超必殺技を使ったかどうか
	bool m_isSuperAttackUsed;
	//ガード耐久値
	float m_guardHp;
	//ガード耐久が回復し始めるまでの残りフレーム
	int m_guardRecoverWait;
};

