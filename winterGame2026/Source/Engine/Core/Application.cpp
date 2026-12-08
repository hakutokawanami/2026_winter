#include "Application.h"
#include"Game.h"
#include"ResourceManager.h"
#include"Game/Scene/SceneController.h"
#include"Game/Scene/TitleScene.h"
#include"Game/Scene/GameScene.h"
#include"Game/Scene/DebugScene.h"
#include"Game/Battle/AttackData.h"
#include<DxLib.h>

Application::Application() :
	m_windowSize({ Game::kScreenWidth,Game::kScreenHeight })
{

}

Application::~Application()
{

}

Application& Application::GetInstance()
{
	static Application instance;
	return instance;
}

bool Application::Init()
{
#ifdef _DEBUG
	//ウィンドウサイズ設定
	SetGraphMode(m_windowSize.w, m_windowSize.h, Game::kColorBitNum);
	//ウィンドウ
	ChangeWindowMode(true);
#else 
	//フルスクリーン
//	ChangeWindowMode(false);
	ChangeWindowMode(true);
//	m_windowSize.w = 1920;
//	m_windowSize.h = 1080;
	//ウィンドウサイズ設定
	SetGraphMode(m_windowSize.w, m_windowSize.h, Game::kColorBitNum);
#endif // _DEBUG

	//ウィンドウのタイトル設定
	SetMainWindowText(L"3D格ゲー(仮)");
	//文字コードの設定
	SetUseCharCodeFormat(DX_CHARCODEFORMAT_UTF8);
	// サンプル数, 品質
	SetFullSceneAntiAliasingMode(4, 2);   

	if (DxLib_Init() == -1)
	{
		return false;
	}

	// 描画対象をバックバッファに変更
	SetDrawScreen(DX_SCREEN_BACK);
	// カリングの設定
	SetUseBackCulling(true);
	//ライティングの計算を行うかどうかの設定
	SetUseLighting(true);
	//環境光(光の当たらない面が真っ黒にならないようにする)
	SetGlobalAmbientLight(GetColorF(0.3f, 0.3f, 0.3f, 0.0f));
	// カメラの近くと遠くの距離を設定
	SetCameraNearFar(100.0f, 10000.0f);
	//背景色変更(仮)
	SetBackgroundColor(0, 70, 70);

	//エフェクトマネージャー初期化
	m_effectManager.Init();
	//エフェクトのロード
	m_effectManager.Load("hit", L"Data/Effect/HitImpact/HitImpact.efk");

	//初期化成功
	return true;
}

void Application::Run()
{
	// Zバッファの設定
	SetUseZBuffer3D(true);	// Zバッファを使います
	SetWriteZBuffer3D(true);	// 描画する物体はZバッファにも距離を書き込む

	auto& resourceManager = ResourceManager::GetInstance();
	resourceManager.LoadResources();
	//技の情報を読み込む
	//(キャラごとに Data/Attack/Character1.csv・Character2.csv)
	AttackTable::LoadAll();

	//シーンの作成
	SceneController SceneController;

#ifdef _DEBUG
	SceneController.ChangeScene(std::make_shared<DebugScene>(SceneController));
#else
	SceneController.ChangeScene(std::make_shared<TitleScene>(SceneController));
#endif // _DEBUG

	while (ProcessMessage() != -1)
	{
		// このフレームの開始時間を取得
		LONGLONG start = GetNowHiPerformanceCount();

		// 前のフレームに描画した内容をクリアする
		ClearDrawScreen();

		//ここにゲームの処理を書く
		SceneController.Update();
		SceneController.Draw();

		//------------------------
		ScreenFlip();

#ifdef _DEBUG
		//escキーを押したらゲームを強制終了	
		if (CheckHitKey(KEY_INPUT_ESCAPE))
		{
			SceneController.PopScene();
			break;
		}
#endif // DEBUG

		if (SceneController.IsGameEnd())
		{
			break;
		}

		//フレームレート固定
		while (GetNowHiPerformanceCount() - start < 16667)
		{
			// 待機中もメッセージ処理を行い、CPU を完全に占有しないようにする
			ProcessMessage();
			Sleep(0);
		}
	}
}

void Application::Terminate()
{
	auto& resourceManager = ResourceManager::GetInstance();
	resourceManager.ReleaseResources();
	m_effectManager.End();
	DxLib_End();
}

const Size& Application::GetWindowSize() const
{
	return m_windowSize;
}


