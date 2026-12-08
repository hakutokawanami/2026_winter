#include "GameScene.h"
#include"TitleScene.h"
#include"SceneController.h"
#include"Engine/Core/Application.h"
#include"Game/Player/Player.h"
#include"Engine/Core/ResourceManager.h"
#include"Game/Common/PlayerID.h"
#include"Game/Camera/BattleCamera.h"
#include"Game/Camera/State/CameraSuperState.h"
#include"Game/Camera/State/CameraSuperHitState.h"
#include"Game/Battle/BattleManager.h"
#include"Engine/Input/InputManager.h"
#include"Engine/Input/PadInputSource.h"
#include"Engine/Input/DummyInputSource.h"
#include"Game/Cpu/CpuInputSource.h"
#include"Game/Battle/RoundManager.h"
#include"Game/Battle/BattleUI.h"
#include<DxLib.h>

namespace
{
	//フェードにかかる時間
	constexpr int kFadeInterval = 60;

	//キャラクターIDをモデルタイプに変換する
	ModelType ToModelType(CharacterID id)
	{
		if (id == CharacterID::character1)
		{
			return ModelType::player1;
		}
		else
		{
			return ModelType::player2;
		}
	}
}

GameScene::GameScene(SceneController& controller, const MatchSetting& matchSetting) :
	SceneBase(controller),
	m_timeScale(1.0f),
	m_timeAccum(0.0f)
{
	//フェードイン
	m_update = &GameScene::FadeInUpdate;
	//フェード用描画
	m_draw = &GameScene::FadeDraw;
	//フェード用のフレームカウンター初期化
	m_frame = kFadeInterval;
	//リソースマネージャー	
	auto& resourceManager = ResourceManager::GetInstance();
	//バトルマネージャー生成
	m_battleManager = std::make_unique<BattleManager>();

	//プレイヤー生成
	m_player1 = std::make_unique<Player>(PlayerID::P1,matchSetting.p1, resourceManager.GetModel(ToModelType(matchSetting.p1)), m_battleManager.get());
	m_player2 = std::make_unique<Player>(PlayerID::P2,matchSetting.p2, resourceManager.GetModel(ToModelType(matchSetting.p2)), m_battleManager.get());

	//プレイヤー初期化
	m_player1->Init();
	m_player2->Init();

	//入力設定
	if (matchSetting.gameMode == GameMode::vsPlayer)
	{
		m_player1->SetInputSource(std::make_unique<PadInputSource>(m_player1->GetPlayerID()));
		m_player2->SetInputSource(std::make_unique<PadInputSource>(m_player2->GetPlayerID()));
	}
	else if (matchSetting.gameMode == GameMode::vsCpu)
	{
		m_player1->SetInputSource(std::make_unique<PadInputSource>(m_player1->GetPlayerID()));
		m_player2->SetInputSource(std::make_unique<CpuInputSource>(*m_player2, matchSetting.cpuLevel));
	}
	else if (matchSetting.gameMode == GameMode::training)
	{
		m_player1->SetInputSource(std::make_unique<PadInputSource>(m_player1->GetPlayerID()));
		m_player2->SetInputSource(std::make_unique<DummyInputSource>());
	}

	//バトルマネージャー初期化
	m_battleManager->Init(m_player1.get(), m_player2.get());
	//プレイヤーの方向を相手に向ける
	m_player1->OpponentRotate();
	m_player1->ApplyDxLibMatrix();
	m_player2->OpponentRotate();
	m_player2->ApplyDxLibMatrix();
	//カメラ生成
	m_camera = std::make_unique<BattleCamera>();
	m_camera->Init(m_player1.get(), m_player2.get());
	//ラウンドマネージャー生成
	m_roundManager = std::make_unique<RoundManager>();
	//ラウンドマネージャー初期化
	m_roundManager->Init();
	//バトルUI生成
	m_battleUI = std::make_unique<BattleUI>();
}

GameScene::~GameScene()
{
}

void GameScene::Update()
{
	(this->*m_update)();
}

void GameScene::Draw()
{
	(this->*m_draw)();
}

void GameScene::FadeInUpdate()
{
	if (--m_frame <= 0)
	{
		m_update = &GameScene::NormalUpdate;
		m_draw = &GameScene::NormalDraw;
		return;
	}

	//プレイヤー更新
	m_player1->Update();
	m_player2->Update();
	//バトルマネージャー更新
	m_battleManager->Update();
	//カメラ更新
	m_camera->Update();
}

void GameScene::NormalUpdate()
{
	auto& input = InputManager::GetInstance();
	input.Update();

	m_timeAccum += m_timeScale;
	while (m_timeAccum >= 1.0f)
	{
		m_timeAccum -= 1.0f;

		//操作していいかをセットする
		m_player1->SetCanControl(m_roundManager->CanControl());
		m_player2->SetCanControl(m_roundManager->CanControl());
		//プレイヤー更新(超必殺技の演出やヒットストップで止められている人はUpdateを呼ばないので、アニメも位置もそのまま止まる)
		//(それぞれ動かす直前に調べるので、P1が出したフレームからP2はすぐ止まる)
		//(止まっている間も入力だけは更新して、押したボタンを先行入力に残す)
		if (m_battleManager->IsPaused(m_player1->GetPlayerID()))
		{
			m_player1->UpdateInput();
		}
		else
		{
			m_player1->Update();
		}
		if (m_battleManager->IsPaused(m_player2->GetPlayerID()))
		{
			m_player2->UpdateInput();
		}
		else
		{
			m_player2->Update();
		}

		//バトルマネージャー更新
		m_battleManager->Update();

		//ラウンドマネージャー更新(演出中は制限時間を減らさない)
		//(当たったあとの演出中はKOの判定も待つ。最後の一撃で体力が0になっても、演出を最後まで見せてからKOにする)
		if (!m_battleManager->IsSuperPause() && !m_battleManager->IsSuperCinematic())
		{
			m_roundManager->Update(*m_player1, *m_player2);
		}
	}

	//イベントを確かめる
	for (const auto& event : m_battleManager->GetBattleEvents())
	{
		//カメラシェイク
		if (event.isShake)
		{
			m_camera->ShakeStart();
		}

		switch (event.type)
		{
		case BattleManager::BattleEventType::superStart:
			//超必殺技を出した人をアップで映すカメラにする
			m_camera->ChangeState(std::make_unique<CameraSuperState>(*m_camera, m_battleManager->GetPlayer(event.player)));
			break;
		case BattleManager::BattleEventType::superHit:
			//超必殺技が当たったら、攻撃ごとに切り替わる演出のカメラにする
			m_camera->ChangeState(std::make_unique<CameraSuperHitState>(*m_camera,
				m_battleManager->GetPlayer(event.player),
				m_battleManager->GetOpponentPlayer(event.player)));
			break;
		default:
			break;
		}
	}
	//イベントをクリア
	m_battleManager->ClearEvent();

	//カメラ更新
	m_camera->Update();
	
	//ラウンド間のプレイヤーのリセット
	if (m_roundManager->IsResetRequest())
	{
		//フェードアウト
		m_update = &GameScene::FadeOutUpdate;
		//フェード用描画
		m_draw = &GameScene::FadeDraw;
	}

#ifdef _DEBUG
	if (input.IsTriggered(m_player1->GetPlayerID(),"SELECT"))
	{
		m_timeAccum += 1.0f;
	}

	if (input.IsTriggered(m_player1->GetPlayerID(), "START"))
	{
		if (m_timeScale == 1.0f)
		{
			m_timeScale = 0.0f;
		}
		else
		{
			m_timeScale = 1.0f;
		}
	}
#endif // _DEBUG

}

void GameScene::FadeOutUpdate()
{
	if (++m_frame >= kFadeInterval)
	{
		if (m_roundManager->IsMatchEnd())
		{
			m_controller.ChangeScene(std::make_unique<TitleScene>(m_controller));
			return;
		}
		m_player1->RoundReset();
		m_player2->RoundReset();

		m_update = &GameScene::FadeInUpdate;
		return;
	}

	//プレイヤー更新
	m_player1->Update();
	m_player2->Update();
	//バトルマネージャー更新
	m_battleManager->Update();
	//カメラ更新
	m_camera->Update();
}

void GameScene::NormalDraw()
{
	auto& wsize = Application::GetInstance().GetWindowSize();

	m_battleManager->Draw();

	m_player1->Draw();
	m_player2->Draw();

	DrawGrid();

	m_battleUI->Draw(*m_roundManager,*m_player1,*m_player2);

#ifdef _DEBUG
	DrawFormatString(static_cast<int>(wsize.w / 2.0f), static_cast<int>(wsize.h / 2.0f), 0xffffff, L"GAMESCENE");
	//スティック入力履歴(P1は左上、P2は右上)
	auto& input = InputManager::GetInstance();
	input.DebugDrawStickHistory(PlayerID::P1, wsize.w - 260, 16);
	input.DebugDrawStickHistory(PlayerID::P2, wsize.w - 120, 16);

	DrawFormatString(10, 460, 0xffffff, L"FPS:%f", GetFPS());
	DrawFormatString(10, 480, 0xffffff, L"RefreshRate:%d", GetRefreshRate());
#endif // _DEBUG
}

void GameScene::FadeDraw()
{
	NormalDraw();

	auto& wsize = Application::GetInstance().GetWindowSize();
	//フェード処理
	float rate = static_cast<float>(m_frame) / static_cast<float>(kFadeInterval);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast <int>(255 * rate));
	DrawBox(0, 0, wsize.w, wsize.h, 0x000000, true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, static_cast <int>(255 * rate));
}

void GameScene::DrawGrid()
{
	// 直線の始点と終点
	VECTOR startPos;
	VECTOR endPos;

	for (int z = -500; z <= 500; z += 100)
	{
		startPos = VGet(-500.0f, 0.0f, static_cast<float>(z));
		endPos = VGet(500.0f, 0.0f, static_cast<float>(z));
		DrawLine3D(startPos, endPos, 0xff0000);
	}
	for (int x = -500; x <= 500; x += 100)
	{
		startPos = VGet(static_cast<float>(x), 0.0f, -500.0f);
		endPos = VGet(static_cast<float>(x), 0.0f, 500.0f);
		DrawLine3D(startPos, endPos, 0x0000ff);
	}
}

void GameScene::DebugDrawHpBar(const Player& player, bool isLeft)
{
	auto& wsize = Application::GetInstance().GetWindowSize();
	constexpr int kBarWidth = 500;
	constexpr int kBarHeight = 24;
	constexpr int kMarginX = 40;
	constexpr int kBarY = 30;

	const float rate = static_cast<float>(player.GetHp()) / Player::kMaxHp;
	const int fill = static_cast<int>(kBarWidth * rate);
	const int x = isLeft ? kMarginX : wsize.w - kMarginX - kBarWidth;

	//背景(減った部分)
	DrawBox(x, kBarY, x + kBarWidth, kBarY + kBarHeight, 0x502020, true);
	//残りHP(画面の中央側から減っていく)
	if (isLeft)
	{
		DrawBox(x, kBarY, x + fill, kBarY + kBarHeight, 0xffd040, true);
	}
	else
	{
		DrawBox(x + kBarWidth - fill, kBarY, x + kBarWidth, kBarY + kBarHeight, 0xffd040, true);
	}
	//枠
	DrawBox(x, kBarY, x + kBarWidth, kBarY + kBarHeight, 0xffffff, false);
}
