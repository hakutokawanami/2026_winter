#pragma once
#include"Engine/Math/Vector2.h"
#include"EffectManager.h"

class Application
{
private:
	//newも変数宣言もできなくする
	Application();
	//コピーコンストラクタも無効にする
	Application(const Application& app) = delete;
	//代入も無効にする
	void operator = (const Application& app) = delete;
public:
	~Application();
	/// <summary>
	/// アプリケーションのシングルトンインスタンスを取得
	/// </summary>
	/// <returns>Application</returns>
	static Application& GetInstance();
	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <returns>初期化成功:true / 初期化失敗 : false</returns>
	bool Init();
	/// <summary>
	/// アプリケーションをスタートする
	/// ゲームループを内蔵
	/// </summary>
	void Run();
	/// <summary>
	/// アプリケーション終了処理
	/// </summary>
	void Terminate();
	/// <summary>
	/// ウィンドウのサイズを取得する関数
	/// </summary>
	/// <returns>ウィンドウサイズ</returns>
	const Size& GetWindowSize()const;
	/// <summary>
	/// エフェクトマネージャー取得
	/// </summary>
	/// <returns></returns>
	EffectManager& GetEffectManager() { return m_effectManager; }

private:
	//ウィンドウサイズ
	Size m_windowSize;
	//エフェクトマネージャー
	EffectManager m_effectManager;
};