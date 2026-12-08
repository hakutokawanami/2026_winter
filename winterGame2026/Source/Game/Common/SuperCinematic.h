#pragma once
#include<array>
#include<numbers>

/// <summary>
/// 超必殺技が当たったあとの演出の設定
/// (出した側・当たった側・カメラで同じ数字を使うので1か所にまとめる)
/// </summary>
namespace SuperCinematic
{
	//出した側のアニメ(2人1組のアニメ。FS3のFury01)
	constexpr const wchar_t* kAttackAnimName = L"Armature|Fury01";
	//当たった側のアニメ(Fury01と組になっているHit_Fury01)
	constexpr const wchar_t* kVictimAnimName = L"Armature|HitFury01";
	//アニメの再生速度
	//(素材が60fpsなので、1.0にするとアニメの1フレームがゲームの1フレームになり、実時間どおりに流れる)
	constexpr float kAnimSpeed = 1.0f;

	//演出を始めるときの2人の距離
	//(2つのアニメは、この距離で向かい合って作られている。素材で約1.72m)
	constexpr float kDistance = 500.0f;

	//演出全体の長さ(Fury01の長さ。これが終わると出した側は待機に戻る)
	constexpr int kTotalFrame = 256;

	//攻撃が当たるフレーム(当たった側のアニメで体がのけぞるフレーム)
	//ここでダメージを与えて、カメラを揺らす
	constexpr std::array<int, 5> kHitFrames = { 87, 123, 140, 172, 199 };

	/// <summary>
	/// 何を中心に映すか
	/// </summary>
	enum class Subject
	{
		attacker,	//出した側
		victim,		//当たった側
		center		//2人の真ん中
	};

	/// <summary>
	/// カメラの置き方
	/// </summary>
	struct Shot
	{
		//映すものからの距離
		float distance;
		//向きの角度(ラジアン)
		//0で「出した側から見た正面(相手のいる方向)」、πで反対側(出した側の背中側)
		//プラスとマイナスで左右が変わる
		float angle;
		//カメラの高さ
		float height;
		//注視点の高さ
		float targetHeight;
	};

	/// <summary>
	/// 1つのカット(カメラが切り替わってから次に切り替わるまで)
	/// </summary>
	struct Cut
	{
		//このカットが始まるフレーム(カットが変わる瞬間は補間せずにパッと切り替える)
		int startFrame;
		//映すもの
		Subject subject;
		//カットの始めの置き方 → 終わりの置き方(この間をゆっくり動かす)
		Shot from;
		Shot to;
	};

	constexpr float kPi = std::numbers::pi_v<float>;

	//カットの並び(startFrameの小さい順。当たる瞬間にカメラを切り替える)
	constexpr Cut kCuts[] =
	{
		//構え：出した側の顔に寄る(発動のアップと同じ側から)
		{   0, Subject::attacker, { 330.0f, -0.50f, 230.0f, 300.0f }, { 260.0f, -0.30f, 250.0f, 300.0f } },
		//踏み込み：真横から引きで、2人の間が詰まるところを見せる
		{  64, Subject::center,   { 720.0f,  kPi * 0.5f, 220.0f, 220.0f }, { 620.0f,  kPi * 0.5f, 220.0f, 220.0f } },
		//1発目：出した側の肩越しに、殴られる相手を見る
		{  87, Subject::center,   { 520.0f,  kPi + 0.35f, 330.0f, 260.0f }, { 470.0f,  kPi + 0.30f, 320.0f, 260.0f } },
		//2発目：当たった側の顔を斜め前から
		{ 123, Subject::victim,   { 300.0f,  kPi - 0.90f, 260.0f, 290.0f }, { 340.0f,  kPi - 0.80f, 260.0f, 290.0f } },
		//3発目：下からあおって、出した側を大きく見せる
		{ 140, Subject::center,   { 380.0f,  1.40f,  40.0f, 300.0f }, { 330.0f,  1.30f,  60.0f, 330.0f } },
		//4発目：反対側に回る
		{ 172, Subject::center,   { 420.0f, -1.90f, 260.0f, 260.0f }, { 380.0f, -1.80f, 260.0f, 260.0f } },
		//とどめ：吹き飛ぶ相手を追いながら引いていく
		{ 199, Subject::victim,   { 450.0f, -1.30f, 250.0f, 150.0f }, { 900.0f, -1.00f, 400.0f, 100.0f } },
	};
}
