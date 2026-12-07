#include "PlayerThrowSuccessState.h"
#include"PlayerIdleState.h"
namespace
{
	//アニメーションのブレンドにかけるフレーム数
	constexpr float kThrowSuccessBlendTime = 10.0f;
}

PlayerThrowSuccessState::PlayerThrowSuccessState(Player& player, const AttackData& attack, bool isBack):
	PlayerStateBase(player),
	m_attack(attack),
	m_frame(0),
	m_isBack(isBack)
{
}

void PlayerThrowSuccessState::Enter()
{
	//後ろ投げは、相手を飛び越えて反対側に回り込むアニメ(Throw04)
	//(アニメの移動をそのまま位置に足すので、投げ終わると左右が入れ替わる)
	const wchar_t* animName = m_isBack ? Player::kBackThrowAnimName : Player::kThrowAnimName;
	m_animationController.Play(animName, false, kThrowSuccessBlendTime);
	m_animationController.RootLocked();
}

void PlayerThrowSuccessState::Update()
{
	m_frame++;

	if (!m_animationController.IsEnd())
	{
		return;
	}

	if (!m_isBack)
	{
		m_player.ChangeState(std::make_unique<PlayerIdleState>(m_player));
		return;
	}

	//後ろ投げのアニメは、最後に体が後ろ(=回り込んだ先の相手のほう)を向いて終わる
	//モデルの向きは投げの間ずっと固定しているので、ここで相手のほうへ一気に向け直して、
	//待機アニメもブレンドなしで切り替える
	//(ブレンドすると、後ろ向きのポーズから前向きのポーズへ体がぐるっと回って見えるため)
	//ChangeStateで自分(this)は消えるので、使うものは先にローカルに持っておく
	Player& player = m_player;
	AnimationController& animation = m_animationController;
	player.OpponentRotate();
	player.ChangeState(std::make_unique<PlayerIdleState>(player));
	animation.Play(Player::kIdleAnimName, true, 0.0f, 0.5f, true);
}

void PlayerThrowSuccessState::Exit()
{
}
