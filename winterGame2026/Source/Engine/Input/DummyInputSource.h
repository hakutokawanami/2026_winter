#pragma once
#include "IInputSource.h"

/// <summary>
/// 何も入力しない
/// </summary>
class DummyInputSource : public IInputSource
{
public:
	//ボタンは何も押さない
	bool IsTriggerd(Button button)const override { return false; }
	//スティックは常にニュートラル
	StickDirection GetStickDirection()const override { return StickDirection::neutral; }
	//2回倒しもしない
	bool IsStickDoubleTap(StickDirection dir)const override { return false; }
};