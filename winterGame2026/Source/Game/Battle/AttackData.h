#pragma once
#include"HitBox.h"
#include"Engine/Input/Button.h"
#include"AttackLevel.h"
#include"Game/Common/MatchSetting.h"
#include<string>
#include<deque>

/// <summary>
/// 攻撃が当たったときの相手の反応
/// (CSVには番号で書く。前は吹き飛ぶかどうかの0/1だったので、0と1の意味はそのまま)
/// </summary>
enum class HitReaction
{
	normal,		//0：のけぞる
	knockback,	//1：吹き飛んでダウン
	trip,		//2：その場で転んでダウン(足払いなど)
	count
};

//エディタに表示する名前
inline constexpr const wchar_t* kHitReactionLabels[] =
{
	L"のけぞり", L"吹き飛び", L"転倒"
};

/// <summary>
/// のけぞりの大きさ(CSVには番号で書く)
/// </summary>
enum class HitSize
{
	light,	//0：小さくのけぞる
	heavy,	//1：大きくのけぞる
	count
};

//エディタに表示する名前
inline constexpr const wchar_t* kHitSizeLabels[] =
{
	L"小", L"大"
};

/// <summary>
/// 技の性能
/// </summary>
struct AttackData
{
	//発生フレーム
	int startUp;
	//持続フレーム
	int active;
	//硬直フレーム
	int recovery;
	//ダメージ
	int damage;
	//ヒット時に相手が動けないフレーム
	int hitStun;
	//ガード時に相手が動けないフレーム
	int guardStun;
	//当たったときの相手の反応
	HitReaction reaction = HitReaction::normal;
	//段(上段・中段・下段。設定し忘れても困らないように中段にしておく)
	AttackLevel level = AttackLevel::mid;
	//当たったときに2人とも止まるフレーム(ヒットストップ)
	int hitStop = 0;
	//ヒットしたときに相手が下がる距離
	float knockback = 27.0f;
	//ガードされたときに相手が下がる距離
	float guardKnockback = 0.0f;
	//のけぞりの大きさ(のけぞるときのアニメーションを選ぶ)
	HitSize hitSize = HitSize::light;
};

/// <summary>
/// 技一つの情報
/// </summary>
struct AttackDef
{
	//技の名前(コードから技を探すときに使う)
	std::string name;
	//アニメーション名
	std::wstring animName;
	//アニメーションの再生速度(1フレームに進めるアニメーション時間)
	float animSpeed = 1.0f;
	//アニメーションのブレンドにかけるフレーム数
	float blendTime = 3.0f;
	//攻撃判定を付けるボーンの名前
	std::wstring bone;
	//攻撃判定のもう片方の端のボーンの名前(空ならboneだけを中心にした縦向きのカプセル)
	std::wstring endBone;
	//攻撃判定の長さ
	float length = 0.0f;
	//攻撃判定の半径
	float radius = 25.0f;
	//攻撃判定のボーンの位置からのオフセット
	float offsetY = 0.0f;
	//投げ攻撃かどうか
	bool isThrow = false;
	//ダメージを受けるフレーム
	int takeDamageFrame = 0;
	//コンボで次に出す攻撃の名前
	std::string next;
	//先行入力のフレーム
	int bufferFrame = 0;
	//次の技に切り替えるフレーム
	int cancelFrame = 0;
	//コンボの次の技を出すボタン(コンボが無い技はButton::count)
	Button nextButton = Button::count;
	//移動し始めるフレーム
	int moveStart = 0;
	//移動するフレーム
	int moveFrame = 0;
	//移動する距離
	float moveDistance = 0;
	//技を出してから無敵が続くフレーム(0なら無敵なし。打撃も投げも当たらない)
	int invincibleEnd = 0;

	//技性能
	AttackData data = {};

	/// <summary>
	/// 攻撃判定のカプセルの情報を取得する
	/// (boneは中の文字列を指しているので、技の情報より長く持たないこと)
	/// </summary>
	/// <returns></returns>
	BoneCapsuleDef GetBox()const
	{
		return { bone.c_str(), length, radius, offsetY, endBone.empty() ? nullptr : endBone.c_str() };
	}

	/// <summary>
	/// 技の全体フレームを取得する
	/// </summary>
	/// <returns></returns>
	int GetTotalFrame()const { return data.startUp + data.active - 1 + data.recovery; }
};

/// <summary>
/// 1キャラ分の技の情報をファイルから読み込んで持っておくクラス
/// (キャラの数だけあり、GetInstance(キャラ)で取り出す)
/// </summary>
class AttackTable
{
private:
	AttackTable() = default;
	AttackTable(const AttackTable&) = delete;
	void operator=(const AttackTable&) = delete;

public:
	/// <summary>
	/// キャラごとの技の表を取得する
	/// </summary>
	/// <param name="id">キャラ</param>
	/// <returns></returns>
	static AttackTable& GetInstance(CharacterID id);
	/// <summary>
	/// 全キャラの技の表をファイルから読み込む
	/// </summary>
	static void LoadAll();

	/// <summary>
	/// ファイルから技の情報を読み込む
	/// </summary>
	/// <param name="path">CSVのパス(Saveのときもこのパスに書き出す)</param>
	/// <returns>読み込めた:true / ファイルが無い:false</returns>
	bool Load(const std::string& path);
	/// <summary>
	/// 技の情報を、読み込んだファイルに書き出す
	/// </summary>
	/// <returns>書き出せた:true / 失敗:false</returns>
	bool Save()const;
	/// <summary>
	/// 読み込んだファイルのパス(エディタの表示用)
	/// </summary>
	/// <returns></returns>
	const std::string& GetPath()const { return m_path; }

	/// <summary>
	/// 名前から技を探す
	/// </summary>
	/// <param name="name">技の名前</param>
	/// <returns></returns>
	const AttackDef& Get(const std::string& name)const;
	/// <summary>
	/// 名前の技があるかどうか
	/// </summary>
	/// <param name="name">技の名前</param>
	/// <returns></returns>
	bool Contains(const std::string& name)const;

	/// <summary>
	/// 技の数を取得する(エディタ用)
	/// </summary>
	/// <returns></returns>
	size_t GetCount()const { return m_attacks.size(); }
	/// <summary>
	/// 番号から技を取得する(エディタ用)
	/// </summary>
	/// <param name="index">番号</param>
	/// <returns></returns>
	AttackDef& GetAt(size_t index) { return m_attacks[index]; }
	/// <summary>
	/// 技を追加する(エディタ用)
	/// </summary>
	/// <param name="def">追加する技</param>
	void Add(const AttackDef& def) { m_attacks.push_back(def); }

private:
	//技の一覧
	//(dequeは後ろに追加しても他の要素の場所が変わらないので、参照を持っていても安全)
	std::deque<AttackDef>m_attacks;
	//読み込んだファイルのパス
	std::string m_path;
};
