#pragma once
#include"Engine/Math/Vector3.h"
#include<map>
#include<string>

class EffectManager
{
public:
	EffectManager();
	~EffectManager();
	void Init();
	void End();
	void Load(const std::string& name, const wchar_t* path);
	int Play(const std::string& name, Vector3 pos, float yaw, float extend = 10.0f);

	void Update();
	void Draw();

	void StopAll();
private:
	std::map<std::string, int>m_effects;
};
