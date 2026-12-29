#pragma once

struct players_api
{
	virtual size_t GetMaxClients() = 0;
	virtual bool Init() = 0;
	virtual engine_client GetClient(size_t index) = 0;
	virtual model_t* GetModel(size_t model_index) = 0;
};

struct rehlds_api : players_api
{
	bool Init() override
	{
#ifdef _WIN32
		if (GetModuleHandleA("hw.dll"))
		{
			return false;
		}
#endif
		return RehldsApi_Init();
	}
	engine_client GetClient(size_t index) override
	{
		return { g_RehldsSvs->GetClient_t(index), CLIENT_LAYOUT_LEGACY };
	}
	size_t GetMaxClients() override
	{
		return g_RehldsSvs->GetMaxClients();
	}
	model_t* GetModel(size_t model_index)
	{
		return g_RehldsApi->GetServerData()->GetModel(model_index);
	}
};


struct hlds_api : players_api
{
	bool Init() override
	{
#ifdef _WIN32
		const char* engine = GetModuleHandleA("hw.dll") ? "hw.dll" : "swds.dll";
		svs = decltype(svs)(PatternScan::FindPattern("A1 *? ? ? ? 83 C4 ? 85 C0 74 ? 68 ? ? ? ? E8 ? ? ? ? 83 C4 ? C3 8B 0D ? ? ? ?", engine));
		sv = decltype(sv)(PatternScan::FindPattern("A1 *? ? ? ? 85 C0 74 ? DD ? ? ? ? ? A1 ? ? ? ?", engine));
		if (!svs || !sv)
			InitHL25(engine);

#elif __linux__
		svs = decltype(svs)(PatternScan::FindPattern("83 3D *? ? ? ? ? 0F 9F C0 89 04 24 E8 ? ? ? ? A1 ? ? ? ?", "engine_i486.so"));
		sv = decltype(sv)(PatternScan::FindPattern("A1 *? ? ? ? 85 C0 75 ? 83 C4 ? 5B 5E", "engine_i486.so"));
#endif
		return svs != nullptr && sv != nullptr;
	};
	engine_client GetClient(size_t index) override
	{
		return { reinterpret_cast<const byte*>(svs->clients) + index * layout->size, *layout };
	};
	size_t GetMaxClients() override
	{
		return svs->maxclients;
	};
	model_t* GetModel(size_t model_index)
	{
		return sv->models[model_index];
	}
#ifdef _WIN32
	// Half-Life 25th Anniversary. The patterns contain the edict and frames offsets and both struct sizes
	// from CLIENT_LAYOUT_HL25, so an engine with a different layout is rejected instead of being misread.
	void InitHL25(const char* engine)
	{
		// pfnGetPlayerUserId
		const auto server = PatternScan::FindPattern("83 3D *? ? ? ? 00 56 74 ? 8B 55 08 85 D2 74 ? 8B 35 ? ? ? ? 33 C9 A1 ? ? ? ? 85 F6 7E ? 39 90 0C 63 00 00 74 ? 41 05 88 67 00 00", engine);
		const auto clients = PatternScan::FindPattern("83 3D ? ? ? ? 00 56 74 ? 8B 55 08 85 D2 74 ? 8B 35 ? ? ? ? 33 C9 A1 *? ? ? ? 85 F6 7E ? 39 90 0C 63 00 00 74 ? 41 05 88 67 00 00", engine);
		// client frame lookup: imul eax, sizeof(client_frame_t) ... add eax, [client->frames]
		const auto frames = PatternScan::FindPattern("69 C0 70 18 00 00 89 B5 ? ? ? ? 03 87 08 4D 00 00", engine);
		if (!server || !clients || !frames)
			return;

		sv = reinterpret_cast<server_t*>(server);
		svs = reinterpret_cast<server_static_t*>(clients - offsetof(server_static_t, clients));
		layout = &CLIENT_LAYOUT_HL25;
	}
#endif
	server_static_t* svs = nullptr;
	server_t* sv = nullptr;
	const client_layout_t* layout = &CLIENT_LAYOUT_LEGACY;
};
extern std::unique_ptr<players_api> api;