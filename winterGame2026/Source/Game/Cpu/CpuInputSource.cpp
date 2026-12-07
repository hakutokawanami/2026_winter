#include "CpuInputSource.h"
#include"Game/Player/Player.h"
#include"Game/Battle/BattleManager.h"
#include"Game/Battle/AttackData.h"

namespace
{
	//コンボや投げが届く距離
	constexpr float kNearDistance = 180.0f;	
	//これより遠いと近づく
	constexpr float kFarDistance = 450.0f;	

	//相手の攻撃を見てからガードするまでのフレーム数
	constexpr int kReactionFrame = 8;
	//相手の攻撃をガードしようとする確率(%)
	constexpr int kGuardRate = 70;
	//つかまれてから投げ抜けのボタンを押すまでのフレーム数(投げ抜けの受付15F以内に収める)
	constexpr int kThrowBreakReactionFrame = 8;
	//投げ抜けしようとする確率(%)
	constexpr int kThrowBreakRate = 70;
	//コンボを最後まで出そうとする確率(%)
	constexpr int kComboRate = 70;
	//コンボ中にボタンを押す間隔
	constexpr int kComboPressInterval = 6;
	//ガードし続けるフレーム
	constexpr int kGuardActionFrame = 20;
	//しゃがみガードで待つフレーム
	constexpr int kCrouchGuardActionFrame = 25;
	//236+Yのコマンドを入れるのにかけるフレーム(下→右下→前→前+Y の4フレーム)
	constexpr int kRushCommandFrame = 4;
	//近距離で超必殺技を使える状態のとき、使う確率(%)
	constexpr int kSuperAttackRate = 30;
}

CpuInputSource::CpuInputSource(const Player& self):
	m_self(self),
	m_action(Action::wait),
	m_actionTimer(0),
	m_attackButton(Button::X),
	m_guardReactionTimer(-1),
	m_throwBreakTimer(-1),
	m_wasOpponentAttacking(false),
	m_wasThrown(false),
	m_stick(StickDirection::neutral),
	m_triggered{},
	m_doubleTap(StickDirection::neutral),
	m_random(std::random_device{}())
{
}

void CpuInputSource::Update()
{
	//ボタンとダブルタップは「押した1フレームだけ」なので毎フレーム消す
	m_triggered.fill(false);
	m_doubleTap = StickDirection::neutral;

	//相手がいなかったらreturn
	const Player* opponent = m_self.GetBattleManager()->GetOpponentPlayer(m_self.GetPlayerID());
	if (!opponent)
	{
		return;
	}

	//攻撃中かどうか
	const bool isOpponentAttacking = opponent->IsAttacking();
	//相手が攻撃を出した瞬間にガードするかどうかを決める
	if (isOpponentAttacking && !m_wasOpponentAttacking && Random100() < kGuardRate)
	{
		m_guardReactionTimer = kReactionFrame;
	}
	//前のフレームに攻撃していたかどうかを保存
	m_wasOpponentAttacking = isOpponentAttacking;

	//反応が間に合ったらガードに切り替える
	if (m_guardReactionTimer >= 0 && --m_guardReactionTimer < 0)
	{
		StartAction(Action::guard, kGuardActionFrame);
	}

	//つかまれているかどうか
	const bool isThrown = m_self.IsThrown();
	//つかまれた瞬間に投げ抜けするかどうかを決める(つかまれ続けている間は抽選し直さない)
	if (isThrown && !m_wasThrown && Random100() < kThrowBreakRate)
	{
		m_throwBreakTimer = kThrowBreakReactionFrame;
	}
	//前のフレームにつかまれていたかどうかを保存
	m_wasThrown = isThrown;

	//反応が間に合ったら投げ抜けのボタンを押す
	//(つかまれている間はほかの行動は関係ないので、今の行動は変えない)
	if (m_throwBreakTimer >= 0 && --m_throwBreakTimer < 0)
	{
		//X(パンチ)で投げ抜け(Aでもいい)
		m_triggered[static_cast<size_t>(Button::X)] = true;
	}

	//行動が終わったら次の行動を決める
	if (--m_actionTimer <= 0)
	{
		Think();
	}

	switch (m_action)
	{
	case Action::wait:
		m_stick = StickDirection::neutral;
		break;
	case Action::forward:
		m_stick = ToScreen(StickDirection::right);
		break;
	case Action::back:
		m_stick = ToScreen(StickDirection::left);
		break;
	case Action::guard:
	{
		//相手の技の段を見て、正しいガードを選ぶ(毎フレーム見るので、途中で下段に変わってもしゃがむ)
		//・下段         → しゃがみガード(後ろ下)
		//・上段・中段   → 立ちガード(後ろ)
		//(上段はしゃがみガードでも空振りするが、中段と同じく立ちガードにそろえておく)
		const AttackData* attack = opponent->GetAttackData();
		const bool isLow = attack && attack->level == AttackLevel::low;
		m_stick = ToScreen(isLow ? StickDirection::downLeft : StickDirection::left);
		break;
	}
	case Action::crouchGuard:
		//相手の技を見る前から、しゃがみガードで待つ(下段を読んで固める)
		//(中段には当たる。相手が攻撃を出して反応が間に合えば、guardに切り替わって段を見る)
		m_stick = ToScreen(StickDirection::downLeft);
		break;
	case Action::attack:
		m_stick = StickDirection::neutral;
		break;
	case Action::combo:
		//一定間隔でボタンを押して、先行入力でコンボをつなげる
		if (m_actionTimer % kComboPressInterval == 0)
		{
			m_triggered[static_cast<size_t>(m_attackButton)] = true;
		}
		break;
	case Action::rushCommand:
		//残りフレームで 下(2)→右下(3)→前(6)→前(6)+Y と入れていく(プレイヤーと同じコマンド入力で技を出す)
		if (m_actionTimer >= 4)
		{
			m_stick = StickDirection::down;
		}
		else if (m_actionTimer == 3)
		{
			m_stick = ToScreen(StickDirection::downRight);
		}
		else
		{
			m_stick = ToScreen(StickDirection::right);
			if (m_actionTimer == 1)
			{
				m_triggered[static_cast<size_t>(Button::Y)] = true;
			}
		}
		break;
	}
}

bool CpuInputSource::IsTriggerd(Button button) const
{
	return m_triggered[static_cast<size_t>(button)];
}

StickDirection CpuInputSource::GetStickDirection() const
{
	 return m_stick;
}

bool CpuInputSource::IsStickDoubleTap(StickDirection dir) const
{
	return dir != StickDirection::neutral && dir == m_doubleTap;
}

void CpuInputSource::Think()
{
	const float distance = m_self.GetBattleManager()->GetDistance();
	const int random = Random100();

	//相手との距離が遠いとき
	if (distance > kFarDistance)
	{
		if (random < 20)
		{
			//ステップ
			m_doubleTap = ToScreen(StickDirection::right);
			StartAction(Action::wait, 20);
		}
		else
		{
			//前に進む
			StartAction(Action::forward, 30);
		}

		return;
	}
	//相手との距離が中距離のとき
	if (distance > kNearDistance)
	{
		//超必殺技が使えるなら、ときどき使う(体力が減って追い込まれたときの切り札)
		if (m_self.CanSuperAttack() && Random100() < kSuperAttackRate)
		{
			m_triggered[static_cast<size_t>(Button::R)] = true;
			StartAction(Action::attack, 1);
			return;
		}

		if (random < 15)
		{
			//必殺技(236+Yの突進で遠めから差し込む)
			StartAction(Action::rushCommand, kRushCommandFrame);
		}
		else if (random < 25)
		{
			//踏み込み攻撃
			m_attackButton = Button::Y;
			StartAction(Action::attack, 1);
			m_triggered[static_cast<size_t>(Button::Y)] = true;
		}
		else if (random < 65)
		{
			//前に進む
			StartAction(Action::forward, 20);
		}
		else if (random < 75)
		{
			//後ろに下がる
			StartAction(Action::back, 15);
		}
		else if (random < 85)
		{
			//しゃがみガードで待つ(相手の踏み込み下段を読む)
			StartAction(Action::crouchGuard, kCrouchGuardActionFrame);
		}
		else
		{
			//その場で待つ
			StartAction(Action::wait, 20);
		}
		return;
	}

	//相手との距離が近いとき
	//超必殺技が使えるなら、ときどき使う(体力が減って追い込まれたときの切り札)
	if (m_self.CanSuperAttack() && Random100() < kSuperAttackRate)
	{
		m_triggered[static_cast<size_t>(Button::R)] = true;
		StartAction(Action::attack, 1);
		return;
	}

	if (random < 40)
	{
		//コンボ攻撃
		m_attackButton = Button::X;
		m_triggered[static_cast<size_t>(Button::X)] = true;
		//最後まで出すときは、コンボ全体の長さだけボタンを押し続ける
		const bool fullCombo = Random100() < kComboRate;
		StartAction(fullCombo ? Action::combo : Action::attack, fullCombo ? 60 : 1);
	}
	else if (random < 55)
	{
		//キック
		m_triggered[static_cast<size_t>(Button::A)] = true;
		StartAction(Action::attack, 1);
	}
	else if (random < 70)
	{
		//投げ(XとAを同じフレームに押す)
		//X → Combo01_1 が出て、その出始め(5フレーム以内)にAが先行入力に残っているので、つかみに切り替わる
		m_triggered[static_cast<size_t>(Button::X)] = true;
		m_triggered[static_cast<size_t>(Button::A)] = true;
		StartAction(Action::attack, 1);
	}
	else if (random < 78)
	{
		//後ろに下がる
		StartAction(Action::back, 20);
	}
	else if (random < 90)
	{
		//しゃがみガードで待つ(しゃがんでいると投げも当たらない)
		StartAction(Action::crouchGuard, kCrouchGuardActionFrame);
	}
	else
	{
		//その場で待つ
		StartAction(Action::wait, 15);
	}
}

void CpuInputSource::StartAction(Action action, int frame)
{
	m_action = action;
	m_actionTimer = frame;
}

StickDirection CpuInputSource::ToScreen(StickDirection dir) const
{
	//相手が右にいるなら右が前、左にいるなら左右を反転する
	const bool isRight = m_self.GetBattleManager()->IsOpponentOnRight(m_self.GetPlayerID());
	return isRight ? dir : Mirror(dir);
}

int CpuInputSource::Random100()
{
	return std::uniform_int_distribution<int>(0, 99)(m_random);
}
