#pragma once

/// <summary>
/// 超必殺技の発動演出の時間(フレーム)
/// (プレイヤー・カメラ・バトルマネージャーで同じ数字を使うので1か所にまとめる)
/// </summary>
namespace SuperAttackSetting
{
	//カメラが出した人に寄っている時間
	constexpr int kCloseUpFrame = 40;
	//通常のカメラにパッと戻ってから、攻撃が動き出すまでの間(状況を見せるための短い間)
	constexpr int kAfterCutFrame = 10;
	//動きを止める時間(寄る＋間。これが終わってから攻撃が動き出す)
	constexpr int kPauseFrame = kCloseUpFrame + kAfterCutFrame;
}
