#include "AttackData.h"
#include<DxLib.h>
#include<fstream>
#include<sstream>
#include<vector>
#include<filesystem>
#include<cassert>

namespace
{
	//キャラごとの技の情報のファイル(CharacterIDの順に並べる)
	constexpr const char* kAttackDataPaths[] =
	{
		"Data/Attack/Character1.csv",
		"Data/Attack/Character2.csv",
	};
	static_assert(std::size(kAttackDataPaths) == static_cast<size_t>(CharacterID::count), "キャラを増やしたらファイルも足すこと");
	//1行に必要な項目数(cancelFrameまで)
	//(nextButton以降は空欄だと行末のカンマごと読み飛ばされたり、古いファイルに無かったりするので、必須にはしない)
	constexpr size_t kColumnCount = 19;
	//nextButtonの列番号
	constexpr size_t kNextButtonColumn = 19;
	//攻撃判定のもう片方の端のボーンの列番号(空欄なら1つのボーンだけ)
	constexpr size_t kEndBoneColumn = 20;
	//移動し始めるフレームの列番号
	constexpr size_t kMoveStartColumn = 21;
	//移動するフレームの列番号
	constexpr size_t kMoveFrameColumn = 22;
	//移動する距離の列番号
	constexpr size_t kMoveDistanceColumn = 23;
	//当たったときの反応の列番号(0:のけぞり 1:吹き飛び 2:転倒)
	constexpr size_t kReactionColumn = 24;
	//段の列番号
	constexpr size_t kLevelColumn = 25;
	//ヒットストップの列番号
	constexpr size_t kHitStopColumn = 26;
	//ヒットしたときに下がる距離の列番号
	constexpr size_t kKnockbackColumn = 27;
	//ガードされたときに下がる距離の列番号
	constexpr size_t kGuardKnockbackColumn = 28;
	//のけぞりの大きさの列番号(0:小 1:大)
	constexpr size_t kHitSizeColumn = 29;
	//無敵が続くフレームの列番号
	constexpr size_t kInvincibleEndColumn = 30;
	//ファイルの先頭に書く説明
	constexpr const char* kHeader =
		"# name,anim,animSpeed,blendTime,bone,length,radius,offsetY,startUp,active,recovery,damage,hitStun,guardStun,isThrow,takeDamageFrame,next,bufferFrame,cancelFrame,nextButton,endBone,moveStart,moveFrame,moveDistance,reaction,level,hitStop,knockback,guardKnockback,hitSize,invincibleEnd";

	/// <summary>
	/// その列があって空欄でなければtrue(後から足した列は、古いファイルや空欄なら初期値のままにする)
	/// </summary>
	bool HasColumn(const std::vector<std::string>& items, size_t column)
	{
		return items.size() > column && !items[column].empty();
	}

	/// <summary>
	/// UTF-8の文字列をワイド文字列に変換する
	/// </summary>
	std::wstring ToWide(const std::string& str)
	{
		if (str.empty())
		{
			return {};
		}
		int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), nullptr, 0);
		std::wstring result(size, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), result.data(), size);
		return result;
	}

	/// <summary>
	/// ワイド文字列をUTF-8の文字列に変換する
	/// </summary>
	std::string ToUtf8(const std::wstring& str)
	{
		if (str.empty())
		{
			return {};
		}
		int size = WideCharToMultiByte(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), nullptr, 0, nullptr, nullptr);
		std::string result(size, '\0');
		WideCharToMultiByte(CP_UTF8, 0, str.c_str(), static_cast<int>(str.size()), result.data(), size, nullptr, nullptr);
		return result;
	}

	/// <summary>
	/// 1行をカンマで区切る
	/// </summary>
	std::vector<std::string> Split(const std::string& line)
	{
		std::vector<std::string> result;
		std::stringstream stream(line);
		std::string item;
		while (std::getline(stream, item, ','))
		{
			result.push_back(item);
		}
		return result;
	}
}

AttackTable& AttackTable::GetInstance(CharacterID id)
{
	//キャラの数だけ表を持つ
	static AttackTable instances[static_cast<size_t>(CharacterID::count)];
	const size_t index = static_cast<size_t>(id);
	assert(index < std::size(instances) && "キャラの番号がおかしいです");
	return instances[index];
}

void AttackTable::LoadAll()
{
	for (size_t i = 0; i < std::size(kAttackDataPaths); i++)
	{
		const bool isLoaded = GetInstance(static_cast<CharacterID>(i)).Load(kAttackDataPaths[i]);
		assert(isLoaded && "技のファイルが読み込めません。Data/Attack を確認してください");
	}
}

bool AttackTable::Load(const std::string& path)
{
	//ファイルが無くてもSaveで作れるように、パスは先に覚えておく
	m_path = path;

	std::ifstream file(path);
	if (!file)
	{
		return false;
	}

	m_attacks.clear();

	std::string line;
	while (std::getline(file, line))
	{
		//Windowsの改行の\rを消す
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		//空行と#から始まる行は飛ばす
		if (line.empty() || line[0] == '#')
		{
			continue;
		}

		auto items = Split(line);
		if (items.size() < kColumnCount)
		{
			assert(false && "技のCSV(Data/Attack/CharacterN.csv)の項目が足りない行があります");
			continue;
		}

		AttackDef def;
		def.name = items[0];
		def.animName = ToWide(items[1]);
		def.animSpeed = std::stof(items[2]);
		def.blendTime = std::stof(items[3]);
		def.bone = ToWide(items[4]);
		def.length = std::stof(items[5]);
		def.radius = std::stof(items[6]);
		def.offsetY = std::stof(items[7]);
		def.data.startUp = std::stoi(items[8]);
		def.data.active = std::stoi(items[9]);
		def.data.recovery = std::stoi(items[10]);
		def.data.damage = std::stoi(items[11]);
		def.data.hitStun = std::stoi(items[12]);
		def.data.guardStun = std::stoi(items[13]);
		def.isThrow = (std::stoi(items[14]) != 0);
		def.takeDamageFrame = (std::stoi(items[15]));
		def.next = items[16];
		def.bufferFrame = (std::stoi(items[17]));
		def.cancelFrame = (std::stoi(items[18]));
		if (items.size() > kNextButtonColumn && !items[kNextButtonColumn].empty())
		{
			def.nextButton = FromName(items[kNextButtonColumn]);
			assert(def.nextButton != Button::count && "技のCSV(Data/Attack/CharacterN.csv)のnextButtonはA,B,X,Yのどれかにしてください");
		}
		if (items.size() > kEndBoneColumn && !items[kEndBoneColumn].empty())
		{
			def.endBone = ToWide(items[kEndBoneColumn]);
		}

		//踏み込み(列が無い古いファイルや空欄のときは0のまま=移動しない)
		if (items.size() > kMoveStartColumn && !items[kMoveStartColumn].empty())
		{
			def.moveStart = std::stoi(items[kMoveStartColumn]);
		}
		if (items.size() > kMoveFrameColumn && !items[kMoveFrameColumn].empty())
		{
			def.moveFrame = std::stoi(items[kMoveFrameColumn]);
		}
		if (items.size() > kMoveDistanceColumn && !items[kMoveDistanceColumn].empty())
		{
			def.moveDistance = std::stof(items[kMoveDistanceColumn]);
		}
		//当たったときの反応(列が無い古いファイルや空欄のときはのけぞり)
		if (items.size() > kReactionColumn && !items[kReactionColumn].empty())
		{
			const int reaction = std::stoi(items[kReactionColumn]);
			assert(0 <= reaction && reaction < static_cast<int>(HitReaction::count) && "技のCSV(Data/Attack/CharacterN.csv)のreactionは0,1,2のどれかにしてください");
			if (0 <= reaction && reaction < static_cast<int>(HitReaction::count))
			{
				def.data.reaction = static_cast<HitReaction>(reaction);
			}
		}
		//段(列が無い古いファイルや空欄のときは中段のまま)
		if (items.size() > kLevelColumn && !items[kLevelColumn].empty())
		{
			def.data.level = ToAttackLevel(items[kLevelColumn]);
			assert(def.data.level != AttackLevel::count && "技のCSV(Data/Attack/CharacterN.csv)のlevelはhigh,mid,lowのどれかにしてください");
			//書き間違いのときは中段にしておく
			if (def.data.level == AttackLevel::count)
			{
				def.data.level = AttackLevel::mid;
			}
		}
		//ヒットストップ・ノックバック(列が無い古いファイルや空欄のときは初期値のまま)
		if (HasColumn(items, kHitStopColumn))
		{
			def.data.hitStop = std::stoi(items[kHitStopColumn]);
		}
		if (HasColumn(items, kKnockbackColumn))
		{
			def.data.knockback = std::stof(items[kKnockbackColumn]);
		}
		if (HasColumn(items, kGuardKnockbackColumn))
		{
			def.data.guardKnockback = std::stof(items[kGuardKnockbackColumn]);
		}
		//のけぞりの大きさ(列が無い古いファイルや空欄のときは小)
		if (HasColumn(items, kHitSizeColumn))
		{
			const int size = std::stoi(items[kHitSizeColumn]);
			assert(0 <= size && size < static_cast<int>(HitSize::count) && "技のCSV(Data/Attack/CharacterN.csv)のhitSizeは0か1にしてください");
			if (0 <= size && size < static_cast<int>(HitSize::count))
			{
				def.data.hitSize = static_cast<HitSize>(size);
			}
		}
		//無敵(列が無い古いファイルや空欄のときは無敵なし)
		if (HasColumn(items, kInvincibleEndColumn))
		{
			def.invincibleEnd = std::stoi(items[kInvincibleEndColumn]);
		}
		m_attacks.push_back(def);
	}
	return true;
}

bool AttackTable::Save() const
{
	//フォルダが無ければ作る
	//読み込んでいない表は書き出し先がわからない
	if (m_path.empty())
	{
		return false;
	}

	std::filesystem::create_directories(std::filesystem::path(m_path).parent_path());

	std::ofstream file(m_path);
	if (!file)
	{
		return false;
	}

	file << kHeader << "\n";
	for (const auto& def : m_attacks)
	{
		char line[512];
		snprintf(line, sizeof(line), "%s,%s,%.2f,%.0f,%s,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d,%s,%s,%d,%d,%.1f,%d,%s,%d,%.1f,%.1f,%d,%d",
			def.name.c_str(),
			ToUtf8(def.animName).c_str(),
			def.animSpeed,
			def.blendTime,
			ToUtf8(def.bone).c_str(),
			def.length,
			def.radius,
			def.offsetY,
			def.data.startUp,
			def.data.active,
			def.data.recovery,
			def.data.damage,
			def.data.hitStun,
			def.data.guardStun,
			def.isThrow ? 1 : 0,
			def.takeDamageFrame,
			def.next.c_str(),
			def.bufferFrame,
			def.cancelFrame,
			def.nextButton == Button::count ? "" : ToName(def.nextButton),
			ToUtf8(def.endBone).c_str(),
			def.moveStart,
			def.moveFrame,
			def.moveDistance,
			static_cast<int>(def.data.reaction),
			ToName(def.data.level),
			def.data.hitStop,
			def.data.knockback,
			def.data.guardKnockback,
			static_cast<int>(def.data.hitSize),
			def.invincibleEnd
			);
		file << line << "\n";
	}
	return true;
}

const AttackDef& AttackTable::Get(const std::string& name) const
{
	for (const auto& def : m_attacks)
	{
		if (def.name == name)
		{
			return def;
		}
	}
	assert(false && "技が見つかりません。Data/Attack のキャラのCSVを確認してください");
	//見つからなかったときは何もしない技を返す
	static const AttackDef kEmpty = {};
	return kEmpty;
}

bool AttackTable::Contains(const std::string& name) const
{
	for (const auto& def : m_attacks)
	{
		if (def.name == name)
		{
			return true;
		}
	}
	return false;
}
