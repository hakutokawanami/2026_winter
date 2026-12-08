#pragma once
#include"Game/Common/PlayerID.h"
#include"Engine/Math/Vector3.h"
#include"BattleCollision.h"

class Player;
class BattleManager
{
public:
	BattleManager();
	~BattleManager();
	void Init(Player* player1, Player* player2);
	void Update();
	void Draw();

	/// <summary>
	/// プレイヤー間の中心位置を計算する
	/// </summary>
	/// <param name="pos1">プレイヤー1の位置</param>
	/// <param name="pos2">プレイヤー2の位置</param>
	void CalculateCenter(const Vector3& pos1, const Vector3& pos2);

	/// <summary>
	/// P1からP2への方向ベクトルと距離を計算する
	/// </summary>
	/// <param name="pos1">プレイヤー1の位置</param>
	/// <param name="pos2">プレイヤー2の位置</param>
	void CalculateDirectionAndDistance(const Vector3& pos1, const Vector3& pos2);

	/// <summary>
	/// 指定されたIDのプレイヤーを取得する
	/// </summary>
	/// <param name="id">取得したいプレイヤーのID</param>
	/// <returns></returns>
	Player* GetPlayer(PlayerID id) const;

	/// <summary>
	/// 自分のIDを指定して、相手のプレイヤーを取得する
	/// </summary>
	/// <param name="id">自分のプレイヤーID</param>
	/// <returns></returns>
	Player* GetOpponentPlayer(PlayerID id) const;

	/// <summary>
	/// プレイヤー間の中心位置を取得する
	/// </summary>
	/// <returns></returns>
	Vector3 GetCenterPosition() const;
	/// <summary>
	/// 相手のプレイヤーへの方向ベクトルを取得する
	/// </summary>
	/// <returns></returns>
	Vector3 GetOpponentDirection(PlayerID id) const;
	/// <summary>
	/// プレイヤー間の距離を取得する
	/// </summary>
	/// <returns></returns>
	float GetDistance() const;
	/// <summary>
	/// 右方向へのベクトル
	/// </summary>
	/// <returns></returns>
	Vector3 GetRightDirection() const;

	/// <summary>
	/// 前方向へのベクトル
	/// </summary>
	/// <returns></returns>
	Vector3 GetForwardDirection()const;

	/// <summary>
	/// 相手のプレイヤーが右側にいるかどうか
	/// </summary>
	/// <param name="id">自分のプレイヤーID</param>
	/// <returns></returns>
	bool IsOpponentOnRight(PlayerID id)const;
	/// <summary>
	/// 新しい攻撃の番号を渡す
	/// </summary>
	/// <returns></returns>
	int IssueAttackInstanceID() { return ++m_attackInstanceCounter; }

	/// <summary>
	/// 攻撃の当たった処理をまとめて行う
	/// </summary>
	/// <param name="events"></param>
	void ResolveHits(const std::vector<HitEvent>& hitEvents);
	/// <summary>
	/// 投げ攻撃の当たった処理をまとめて行う
	/// </summary>
	/// <param name="events"></param>
	void ResolveThrowHits(const std::vector<ThrowHitEvent>& throwEvents,const std::vector<HitEvent>& hitEvents);
	
	//バトル中に起きた出来事の種類
	enum class BattleEventType
	{
		hit,         //攻撃が当たった
		superStart,  //超必殺技を出した
		superHit,    //超必殺技が当たった
	};
	//このフレームに起こるイベント
	struct BattleEvent
	{
		//種類
		BattleEventType type = BattleEventType::hit;
		//どのプレイヤーが起こしたか
		PlayerID player = PlayerID::P1;
		//カメラを揺らすかどうか
		bool isShake = false;
	};
	/// <summary>
	/// 超必殺技の発動演出で、出した人以外の動きを止める
	/// </summary>
	/// <param name="user">超必殺技を出したプレイヤー(この人は止めない)</param>
	/// <param name="frame">止めるフレーム数</param>
	void StartSuperPause(PlayerID user, int frame) { m_pauseFrame = frame; m_pauseUser = user; }
	/// <summary>
	/// このプレイヤーは止められているか(超必殺技の発動演出・ヒットストップ)
	/// </summary>
	bool IsPaused(PlayerID id)const { return (m_pauseFrame > 0 && id != m_pauseUser) || m_hitStopFrame > 0; }
	/// <summary>
	/// 超必殺技の発動演出で止めている最中か
	/// </summary>
	bool IsSuperPause()const { return m_pauseFrame > 0; }
	/// <summary>
	/// 超必殺技が当たったあとの演出中か(どちらかのプレイヤーが演出中ならtrue)
	/// </summary>
	bool IsSuperCinematic()const;

	//イベントを積む(ステートから出来事を知らせるとき用)
	void PushEvent(const BattleEvent& event) { m_events.push_back(event); }
	//イベントのクリア
	void ClearEvent() { m_events.clear(); }
	//イベントを取得する
	const std::vector<BattleEvent>& GetBattleEvents()const { return m_events; }
private:
	/// <summary>
	/// ステージから出ないようにする
	/// </summary>
	/// <param name="player"></param>
	/// <returns>戻した量</returns>
	Vector3 ClampToStage(Player& player);
	/// <summary>
	/// 2人を今の真ん中から同じ距離に置き直す(投げや演出で、アニメの位置を合わせるため)
	/// </summary>
	/// <param name="distance">2人の間の距離</param>
	void AlignPlayers(float distance);

	Player* m_player1;
	Player* m_player2;
	// プレイヤー間の中心位置
	Vector3 m_centerPosition;
	//P1からP2への方向ベクトル
	Vector3 m_direction;
	// プレイヤー間の距離
	float m_distance;
	//プレイヤー同士の当たり判定の処理
	BattleCollision m_collision;
	//攻撃の番号のカウンター
	int m_attackInstanceCounter = 0;
	//このフレームに起こるイベント
	std::vector<BattleEvent>m_events;
	//超必殺技の演出で止める残りフレーム
	int m_pauseFrame = 0;
	//超必殺技を出したプレイヤー(この人は止めない)
	PlayerID m_pauseUser = PlayerID::P1;
	//ヒットストップで2人とも止める残りフレーム
	int m_hitStopFrame = 0;
};

