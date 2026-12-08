#include "PlayerSuperVictimState.h"
#include "PlayerDownState.h"
#include "Game/Common/SuperCinematic.h"
#include "Game/Battle/BattleManager.h"

PlayerSuperVictimState::PlayerSuperVictimState(Player& player, int totalDamage) :
	PlayerStateBase(player),
	m_totalDamage(totalDamage),
	m_takenDamage(0),
	m_hitIndex(0),
	m_frame(0)
{
}

void PlayerSuperVictimState::Enter()
{
	//2つのアニメは向かい合って作られているので、相手のほうを向いてから始める
	m_player.OpponentRotate();
	//出した側とずれないように、ブレンドなしで始める
	m_animationController.Play(SuperCinematic::kVictimAnimName, false, 0.0f, SuperCinematic::kAnimSpeed, true);
	m_animationController.RootLocked();
}

void PlayerSuperVictimState::Update()
{
	m_frame++;

	//当たるフレームになったらダメージを受けて、カメラを揺らす
	if (m_hitIndex < SuperCinematic::kHitFrames.size() && m_frame == SuperCinematic::kHitFrames[m_hitIndex])
	{
		TakeHitDamage();
		m_hitIndex++;
		m_battleManager->PushEvent({ .type = BattleManager::BattleEventType::hit, .player = m_player.GetPlayerID(), .isShake = true });
	}

	//アニメが終わったらダウン(倒れたポーズで終わるアニメなので、そのまま寝ている状態につなぐ)
	//(体力が0のときはKOの処理に任せるので、このまま倒れておく)
	if (m_animationController.IsEnd() && m_player.GetHp() > 0)
	{
		m_player.ChangeState(std::make_unique<PlayerDownState>(m_player));
		return;
	}
}

void PlayerSuperVictimState::Exit()
{
}

int PlayerSuperVictimState::GetSuperCinematicFrame() const
{
	return m_frame < SuperCinematic::kTotalFrame ? m_frame : -1;
}

void PlayerSuperVictimState::TakeHitDamage()
{
	const size_t hitCount = SuperCinematic::kHitFrames.size();
	const bool isLast = (m_hitIndex == hitCount - 1);
	//ダメージを当たる回数で分ける(割り切れない分は最後の一撃にまとめる)
	const int damage = isLast ? m_totalDamage - m_takenDamage : m_totalDamage / static_cast<int>(hitCount);
	m_takenDamage += damage;
	//最後の一撃まではKOにしない(途中で体力が0になると、演出の途中でKOが始まってしまうため)
	m_player.ReduceHp(damage, isLast ? 0 : 1);
}
