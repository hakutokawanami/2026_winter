#include "Player.h"
#include"Engine/Animation/AnimationController.h"
#include"Engine/Math/Vector3.h"
#include"Engine/Input/InputManager.h"
#include"Engine/Input/InputBuffer.h"
#include"Engine/Input/IInputSource.h"
#include"Engine/Input/CommandInput.h"
#include"State/PlayerStateBase.h"
#include"State/PlayerIdleState.h"
#include"State/PlayerHitState.h"
#include"State/PlayerGuardHitState.h"
#include"State/PlayerGuardBreakState.h"
#include"State/PlayerThrowHitState.h"
#include"State/PlayerThrowSuccessState.h"
#include"State/PlayerThrowBreakState.h"
#include"State/PlayerDeadState.h"
#include"State/PlayerKnockbackState.h"
#include"State/PlayerTripState.h"
#include"State/PlayerSuperCinematicState.h"
#include"State/PlayerSuperVictimState.h"
#include"Game/Battle/BattleManager.h"
#include"Game/Battle/HitBoxSet.h"
#include"Game/Battle/AttackData.h"
#include<cassert>
#include<algorithm>
#include<DxLib.h>
namespace
{
	//プレイヤーの初期位置
	constexpr Vector3 kPlayer1InitPos = { -200.0f,0.0f,0.0f };
	constexpr Vector3 kPlayer2InitPos = { 200.0f,0.0f,0.0f };
	//プレイヤーのスケール
	constexpr float kPlayer1Scale = 2.057f;
	constexpr float kPlayer2Scale = 0.252f;

	//押し出し判定のカプセルの半径
	constexpr float kPushRadius = 80.0f;
	//押し出し判定のカプセルの高さ
	constexpr float kPushHeight = 400.0f;
	//投げられ判定のカプセルの半径
	constexpr float kThrowedRadius = 80.0f;
	//投げられ判定のカプセルの高さ
	constexpr float kThrowedHeight = 300.0f;

	//やられ判定
	constexpr BoneCapsuleDef kHurtBoxes[] =
	{
		//頭
		{ L"mixamorig:Head",         20.0f, 40.0f, 20.0f },
		//胴体
		{ L"mixamorig:Spine2",       40.0f, 60.0f },
		{ L"mixamorig:Hips",         30.0f, 60.0f },
		//腕(肘と手)
		{ L"mixamorig:LeftForeArm",  20.0f, 30.0f },
		{ L"mixamorig:LeftHand",     10.0f, 28.0f },
		{ L"mixamorig:RightForeArm", 20.0f, 40.0f },
		{ L"mixamorig:RightHand",    10.0f, 28.0f },
		//脚(太もも・膝・足首)
		{ L"mixamorig:LeftUpLeg",    40.0f, 40.0f, -40.0f },
		{ L"mixamorig:LeftLeg",      30.0f, 35.0f },
		{ L"mixamorig:LeftFoot",     10.0f, 32.0f },
		{ L"mixamorig:RightUpLeg",   40.0f, 40.0f, -40.0f },
		{ L"mixamorig:RightLeg",     30.0f, 35.0f },
		{ L"mixamorig:RightFoot",    10.0f, 32.0f },
	};

	//マテリアルの調整(Mixamoの初期値はテカりが強く、影が真っ黒になるため)
	//テカりの色(小さいほどテカらない)
	constexpr float kSpecularColor = 0.15f;
	//テカりの鋭さ(大きいほどテカる範囲が狭くなる)
	constexpr float kSpecularPower = 50.0f;
	//環境光を受ける強さ(大きいほど影の面が明るくなる)
	constexpr float kAmbientColor = 0.35f;

	//ガード耐久の最大値
	constexpr float kMaxGuardHp = 500.0f;

	//ガードしたときに耐久が減る割合
	constexpr float kGuardDamageRate = 1.0f;
	//最後にガードしてから回復し始めるまでのフレーム
	constexpr int kGuardRecoverDelay = 120;
	//1フレームに回復する量
	constexpr float kGuardRecoverSpeed = 2.0f;
	//超必殺技が出せる体力の割合
	constexpr float kSuperAttackHpRate = 0.3f;	
}

Player::Player(PlayerID id, CharacterID characterID, int modelHandle, BattleManager* battleManager) :
	m_playerID(id),
	m_characterID(characterID),
	m_modelHandle(-1),
	m_battleManager(battleManager),
	m_hp(kMaxHp),
	m_canControl(false),
	m_prevRootMotion({}),
	m_rootMotionDirection({}),
	m_guardHp(kMaxGuardHp),
	m_guardRecoverWait(0),
	m_isSuperAttackUsed(false)
{
	//モデル複製
	m_modelHandle = MV1DuplicateModel(modelHandle);
	//マテリアルの調整
	for (int i = 0; i < MV1GetMaterialNum(m_modelHandle); i++)
	{
		MV1SetMaterialSpcColor(m_modelHandle, i, GetColorF(kSpecularColor, kSpecularColor, kSpecularColor, 1.0f));
		MV1SetMaterialSpcPower(m_modelHandle, i, kSpecularPower);
		MV1SetMaterialAmbColor(m_modelHandle, i, GetColorF(kAmbientColor, kAmbientColor, kAmbientColor, 1.0f));
	}
	//アニメーションコントローラー生成
	m_animationController = std::make_unique<AnimationController>(m_modelHandle);

	//================アニメーション登録======================
	//モデルに入っているアニメーションをすべて登録する
	//(技を追加したときにここを書き足さなくていいように)
	const int animNum = MV1GetAnimNum(m_modelHandle);
	for (int i = 0; i < animNum; i++)
	{
		m_animationController->AddAnimation(MV1GetAnimName(m_modelHandle, i));
	}
	//========================================================
	
	//初期アニメーション再生
	m_animationController->Play(kIdleAnimName, true);

	//ステート初期化
	m_state = std::make_unique<PlayerIdleState>(*this);

	//当たり判定生成
	m_hitBoxes = std::make_unique<HitBoxSet>(m_playerID,m_modelHandle);
	//押し出し判定を設定
	m_hitBoxes->SetPushBox(kPushRadius, kPushHeight);
	//やられ判定を設定
	for (const auto& def : kHurtBoxes)
	{
		m_hitBoxes->AddHurtBox(def);
	}
	//投げられ判定を設定
	m_hitBoxes->SetThrowedBox(kPushRadius, kPushHeight);
	//先行入力判定生成
	m_InputBuffer = std::make_unique<InputBuffer>();
	//コマンド入力判定生成
	m_commandInput = std::make_unique<CommandInput>();
}

Player::~Player()
{
	MV1DeleteModel(m_modelHandle);
}

void Player::Init()
{
	if (m_characterID == CharacterID::character1)
	{
		// キャラクター1の初期化処理
		m_transform.SetScale({ kPlayer1Scale, kPlayer1Scale, kPlayer1Scale });
		MV1SetMatrix(m_modelHandle, m_transform.GetWorldMatrix().ChangeDxMat());
	}
	else
	{
		// キャラクター2の初期化処理
		m_transform.SetScale({ kPlayer2Scale, kPlayer2Scale, kPlayer2Scale });
		MV1SetMatrix(m_modelHandle, m_transform.GetWorldMatrix().ChangeDxMat());
	}

	if (m_playerID == PlayerID::P1)
	{
		m_transform.SetPosition(kPlayer1InitPos);
	}
	else
	{
		m_transform.SetPosition(kPlayer2InitPos);
	}
}

void Player::End()
{
}

void Player::Update()
{
	assert(m_state);

	UpdateInput();

	m_state->Update();

	//ガード耐久の回復
	if (m_state->IsGuardBroken())
	{
		//ブレイク中は回復しない(終わったときにExitで満タンに戻る)
	}
	else if (m_guardRecoverWait > 0)
	{
		//最後にガードしてからしばらくは回復しない
		m_guardRecoverWait--;
	}
	else
	{
		m_guardHp = (std::min)(m_guardHp + kGuardRecoverSpeed, kMaxGuardHp);
	}

	//押し出し判定をするかをチェック
	CheckCanPush();

	//起き上がり中などは向きを変えない
	//(原点を軸に回すと、原点から離れた位置にある体が振り回されるため)
	if (!m_state->IsRotationLocked())
	{
		if (m_state->IsFacingOpponent())
		{
			OpponentRotateSmooth();
		}
		else
		{
			OpponentRotate();
		}
	}

	m_animationController->Update();

	if (m_state->UseRootMotion())
	{
		Vector3 motion = m_animationController->GetRootMotion();

		Vector3 delta =  motion - m_prevRootMotion;

		float forward = delta.Dot(m_rootMotionDirection);

		m_transform.Translate(m_rootMotionDirection * forward);

		m_prevRootMotion = motion;
	}

	ApplyDxLibMatrix();
	if (CheckHitKey(KEY_INPUT_1))
	{
		m_hp = kMaxHp * kSuperAttackHpRate;
	}

#ifdef _DEBUG
	
	if (CheckHitKey(KEY_INPUT_1))
	{
		m_hp = kMaxHp * kSuperAttackHpRate;
	}

	StickDirection direction = m_input->GetStickDirection();

	const int x = 100 + static_cast<int>(m_playerID) * 200;
	const int y = 500;

	const int normalColor = GetColor(255, 255, 255);
	const int activeColor = GetColor(255, 0, 0);

	// 現在の方向と一致しているか
	auto GetColorByDirection =
		[&](StickDirection target)
		{
			return direction == target ? activeColor : normalColor;
		};

	// 上段
	DrawFormatString(
		x, y,
		GetColorByDirection(StickDirection::upLeft),
		L"↖"
	);

	DrawFormatString(
		x + 20, y,
		GetColorByDirection(StickDirection::up),
		L"↑"
	);

	DrawFormatString(
		x + 40, y,
		GetColorByDirection(StickDirection::upRight),
		L"↗"
	);

	// 中段
	DrawFormatString(
		x, y + 20,
		GetColorByDirection(StickDirection::left),
		L"←"
	);

	DrawFormatString(
		x + 20, y + 20,
		GetColorByDirection(StickDirection::neutral),
		L"○"
	);

	DrawFormatString(
		x + 40, y + 20,
		GetColorByDirection(StickDirection::right),
		L"→"
	);

	// 下段
	DrawFormatString(
		x, y + 40,
		GetColorByDirection(StickDirection::downLeft),
		L"↙"
	);

	DrawFormatString(
		x + 20, y + 40,
		GetColorByDirection(StickDirection::down),
		L"↓"
	);

	DrawFormatString(
		x + 40, y + 40,
		GetColorByDirection(StickDirection::downRight),
		L"↘"
	);

#endif // _DEBUG
}

void Player::Draw()
{
	MV1DrawModel(m_modelHandle);

#ifdef _DEBUG
	//プレイヤーのポジションのデバッグ表示
	DrawFormatString(10, 50 + static_cast<int>(m_playerID) * 20, 0xffffff, L"Player %d Position: (%.2f, %.2f, %.2f)", static_cast<int>(m_playerID), m_transform.GetPosition().x, m_transform.GetPosition().y, m_transform.GetPosition().z);
	//コマンド入力履歴のデバッグ表示(相手基準のテンキー、右端が最新)
	//履歴はcharの文字列なので、wchar_tの文字列に変換して描画する(数字だけなのでそのままコピーでよい)
	const std::string history = m_commandInput->GetHistoryString();
	const std::wstring historyW(history.begin(), history.end());
	DrawFormatString(10, 570 + static_cast<int>(m_playerID) * 20, 0xffff00, L"P%d CMD:%s", static_cast<int>(m_playerID) + 1, historyW.c_str());
	
	//コマンド判定のデバッグ表示(成立中は赤)
	struct DebugCommand { const char* command; int maxFrame; };
	constexpr DebugCommand kDebugCommands[] =
	{
		{ "236",    15 },
		{ "623",    20 },
		{ "41236",  30 },
		{ "236236", 40 },
	};
	int x = 10;
	const int y = 610 + static_cast<int>(m_playerID) * 20;
	for (const auto& cmd : kDebugCommands)
	{
		const bool isInput = m_commandInput->IsInput(cmd.command, cmd.maxFrame);
		const std::string name = cmd.command;
		DrawFormatString(x, y, isInput ? 0xff0000 : 0x808080, L"%s",
			std::wstring(name.begin(), name.end()).c_str());
		x += 90;
	}
	
	//当たり判定のデバッグ表示
	m_hitBoxes->Draw();

	if (m_state->IsHittable())
	{
		DrawSphere3D(m_transform.position + Vector3{0.0f,kPushHeight + 30.0f,0.0f}, 15.0f, 8, 0xff0000, 0xff0000, true);
	}

	if (m_state->IsThrowable())
	{
		DrawSphere3D(m_transform.position + Vector3{ 0.0f,kPushHeight + 60.0f,0.0f }, 15.0f, 8, 0x00ff00, 0x00ff00, true);
	}
#endif // _DEBUG

}

void Player::ChangeState(std::unique_ptr<PlayerStateBase> newState)
{
	if (m_state)
	{
		m_state->Exit();
	}

	m_state = std::move(newState);

	//アニメーションを変える際に方向を保存しておく
	m_rootMotionDirection = m_battleManager->GetOpponentDirection(m_playerID);

	m_state->Enter();

	m_prevRootMotion = m_animationController->GetRootMotion();
}

void Player::OpponentRotate()
{
	m_transform.SetRotate(
		Quaternion::LookRotation(m_battleManager->GetOpponentDirection(m_playerID),
			Vector3::Up()) * Quaternion::AngleAxis(DX_PI_F, Vector3::Up()));
}

void Player::OpponentRotateSmooth()
{
	const Quaternion target = Quaternion::LookRotation(
		m_battleManager->GetOpponentDirection(m_playerID), Vector3::Up())
		* Quaternion::AngleAxis(DX_PI_F, Vector3::Up());

	m_transform.SetRotate(Quaternion::Slerp(m_transform.GetRotation(), target, 0.2f));
}

void Player::ApplyDxLibMatrix()
{
	MATRIX mat = m_transform.GetWorldMatrix().ChangeDxMat();

	MV1SetMatrix(m_modelHandle,mat);

	Vector3 offset = m_animationController->GetRootOffset();

	mat.m[3][0] -= offset.x;
	mat.m[3][2] -= offset.z;

	MV1SetMatrix(m_modelHandle, mat);
}

bool Player::OnHit(const AttackData& attack)
{
	//今の構えと技の段でガードできるか
	if(CanGuard(attack.level))
	{
		//ガードブレイク(段の読み合いでガードを崩すので、今は使わない)
		if (kUseGuardBreak)
		{
			//ガード耐久を減らす
			m_guardHp = (std::max)(m_guardHp - attack.damage * kGuardDamageRate, 0.0f);
			//しばらく回復しないようにする
			m_guardRecoverWait = kGuardRecoverDelay;

			//耐久がなくなったらガードブレイク
			if (m_guardHp <= 0.0f)
			{
				ChangeState(std::make_unique<PlayerGuardBreakState>(*this));
				return false;
			}
		}

		//ガード(しゃがみガードかどうかは、ステートが変わる前に読んでおく)
		ChangeState(std::make_unique<PlayerGuardHitState>(*this, attack, m_state->IsCrouching()));
		return false;
	}
	else
	{
		// 通常の攻撃
		TakeDamage(attack);
		if (m_hp <= 0)
		{
			ChangeState(std::make_unique<PlayerDeadState>(*this));
			return false;
		}

		//吹き飛び
		if (attack.reaction == HitReaction::knockback)
		{
			ChangeState(std::make_unique<PlayerKnockbackState>(*this));
			return true;
		}

		//その場で転ぶ(足払いなど)
		if (attack.reaction == HitReaction::trip)
		{
			ChangeState(std::make_unique<PlayerTripState>(*this));
			return true;
		}
		
		//のけぞりステートに変更
		ChangeState(std::make_unique<PlayerHitState>(*this, attack));
		return true;
	}
}

bool Player::IsHittable() const
{
	return m_state->IsHittable();
}

bool Player::IsThrowable() const
{
	return m_state->IsThrowable();
}

bool Player::IsCrouching() const
{
	return m_state->IsCrouching();
}

bool Player::CanGuard(AttackLevel level) const
{
	//ガードの構えでなければガードできない
	if (!m_state->IsGuarding())
	{
		return false;
	}
	const bool isCrouch = m_state->IsCrouching();
	switch (level)
	{
	case AttackLevel::high:	return !isCrouch;	//しゃがみには空振りするので、しゃがみでここには来ない
	case AttackLevel::mid:	return !isCrouch;	//立ちガードだけ
	case AttackLevel::low:	return isCrouch;	//しゃがみガードだけ
	default:				return false;
	}
}

void Player::OnThrowHit(const AttackData& attack, bool isBack)
{
	ChangeState(std::make_unique<PlayerThrowHitState>(*this, attack, isBack));
	m_hitBoxes->EndThrowAttack();
	return;
}

void Player::OnThrowSuccess(const AttackData& attack, bool isBack)
{
	ChangeState(std::make_unique<PlayerThrowSuccessState>(*this, attack, isBack));
	m_hitBoxes->EndThrowAttack();
	return;
}

void Player::OnSuperHitSuccess()
{
	ChangeState(std::make_unique<PlayerSuperCinematicState>(*this));
}

void Player::OnSuperHit(const AttackData& attack)
{
	ChangeState(std::make_unique<PlayerSuperVictimState>(*this, attack.damage));
}

int Player::GetSuperCinematicFrame() const
{
	return m_state->GetSuperCinematicFrame();
}

const AttackTable& Player::GetAttackTable() const
{
	return AttackTable::GetInstance(m_characterID);
}

bool Player::IsBackThrowing() const
{
	return m_state->IsBackThrowing();
}

const AttackData* Player::GetAttackData() const
{
	return m_state->GetAttackData();
}

void Player::OnThrowBreak(bool attacker)
{
	ChangeState(std::make_unique<PlayerThrowBreakState>(*this,attacker));
	m_hitBoxes->EndThrowAttack();
	return;
}

bool Player::IsThrown() const
{
	return m_state->IsThrown();
}

bool Player::IsDown() const
{
	return m_state->IsDown();
}

void Player::TakeDamage(const AttackData& attack)
{
	m_hp -= attack.damage;
	if (m_hp <= 0)
	{
		m_hp = 0;
	}
}

void Player::ReduceHp(int damage, int minHp)
{
	//もともとminHpより少ないときは、それ以上減らさない(増やしもしない)
	m_hp = (std::max)(m_hp - damage, (std::min)(minHp, m_hp));
}

void Player::RoundReset()
{
	m_animationController->Play(kIdleAnimName, true, 0.0f);
	ChangeState(std::make_unique<PlayerIdleState>(*this));

	if (m_characterID == CharacterID::character1)
	{
		// キャラクター1の初期化処理
		m_transform.SetScale({ kPlayer1Scale, kPlayer1Scale, kPlayer1Scale });
		MV1SetMatrix(m_modelHandle, m_transform.GetWorldMatrix().ChangeDxMat());
	}
	else
	{
		// キャラクター2の初期化処理
		m_transform.SetScale({ kPlayer2Scale, kPlayer2Scale, kPlayer2Scale });
		MV1SetMatrix(m_modelHandle, m_transform.GetWorldMatrix().ChangeDxMat());
	}

	if (m_playerID == PlayerID::P1)
	{
		m_transform.SetPosition(kPlayer1InitPos);
	}
	else
	{
		m_transform.SetPosition(kPlayer2InitPos);
	}
	m_hp = kMaxHp;
	ResetGuardHp();
	m_guardRecoverWait = 0;
	m_isSuperAttackUsed = false;
	m_InputBuffer->AllClear();
	m_commandInput->Clear();
}

void Player::SetInputSource(std::unique_ptr<IInputSource> input)
{
	m_input = std::move(input);
}

bool Player::IsAttacking() const
{
	return m_state->IsAttacking();
}

bool Player::IsSuperAttacking() const
{
	return m_state->IsSuperAttacking();
}

bool Player::IsThrowing() const
{
	return m_state->IsThrowing();
}

void Player::CheckCanPush()
{
	m_hitBoxes->SetPushBoxActive(true);

	//投げられている間と、超必殺技の演出中は押し合わない(2人の位置はアニメで決める)
	if (m_state->IsThrown() || m_state->GetSuperCinematicFrame() >= 0)
	{
		m_hitBoxes->SetPushBoxActive(false);
	}
}

void Player::UpdateInput()
{
	m_input->Update();

	if (CanControl())
	{
		//先行入力用履歴更新
		m_InputBuffer->Update(*m_input);
		//コマンド入力履歴更新
		m_commandInput->Update(m_input->GetStickDirection(), m_battleManager->IsOpponentOnRight(m_playerID));
	}
}

bool Player::CanSuperAttack() const
{
	const float hpRate = static_cast<float>(m_hp) / static_cast<float>(kMaxHp);
	if(m_isSuperAttackUsed)
	{
		return false;
	}

	return hpRate <= kSuperAttackHpRate;
}

float Player::GetGuardRate() const
{
	//マイナスになっていても0～1に収める
	return std::clamp(m_guardHp / kMaxGuardHp, 0.0f, 1.0f);
}

void Player::ResetGuardHp()
{
	m_guardHp = kMaxGuardHp;
}
