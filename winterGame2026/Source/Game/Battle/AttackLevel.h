#pragma once
#include<array>
#include<string_view>

/// <summary>
/// 技の段(どのガードで防げるか)
/// </summary>
enum class AttackLevel
{
	high,	//上段：立ちガードで防げる。しゃがむと空振りする
	mid,	//中段：立ちガードで防げる。しゃがみガードには当たる
	low,	//下段：しゃがみガードで防げる。立ちガードには当たる
	count
};

//CSVに書く名前
inline constexpr std::array<const char*, static_cast<size_t>(AttackLevel::count)> kAttackLevelNames =
{
	"high","mid","low"
};

//エディタに表示する名前
inline constexpr std::array<const wchar_t*, static_cast<size_t>(AttackLevel::count)> kAttackLevelLabels =
{
	L"上段",L"中段",L"下段"
};

//段を名前にする
inline constexpr const char* ToName(AttackLevel level)
{
	return kAttackLevelNames[static_cast<size_t>(level)];
}

//名前から段にする(見つからなければAttackLevel::count)
inline AttackLevel ToAttackLevel(std::string_view name)
{
	for (size_t i = 0; i < kAttackLevelNames.size(); i++)
	{
		if (name == kAttackLevelNames[i])
		{
			return static_cast<AttackLevel>(i);
		}
	}
	return AttackLevel::count;
}
