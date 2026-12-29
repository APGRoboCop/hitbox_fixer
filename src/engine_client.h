#pragma once

// The layout of the engine's client_t depends on the engine build, so client data must only be
// read through engine_client. Never dereference an engine client_t pointer directly.
struct client_layout_t
{
	size_t size;			// sizeof(client_t)
	size_t fakeclient;
	size_t lastcmd;
	size_t frames;
	size_t edict;
	size_t lw;
	size_t lc;
	size_t frame_size;		// sizeof(client_frame_t)
	size_t frame_entities;	// client_frame_t::entities.entities
};

// HLDS up to build 8684 and ReHLDS
constexpr client_layout_t CLIENT_LAYOUT_LEGACY =
{
	sizeof(client_t),
	offsetof(client_t, fakeclient),
	offsetof(client_t, lastcmd),
	offsetof(client_t, frames),
	offsetof(client_t, edict),
	offsetof(client_t, lw),
	offsetof(client_t, lc),
	sizeof(client_frame_t),
	offsetof(client_frame_t, entities) + offsetof(packet_entities_t, entities)
};

#ifdef _WIN32
// Half-Life 25th Anniversary, taken from build 10210 (Windows). server_static_t and server_t are
// unchanged up to the members used here. The Linux engine needs its own values.
constexpr client_layout_t CLIENT_LAYOUT_HL25 = { 26504, 13544, 13552, 19720, 25356, 26212, 26216, 6256, 6252 };

static_assert(offsetof(server_static_t, clients) == 4 && offsetof(server_static_t, maxclients) == 8
	&& offsetof(server_t, models) == 198992, "server_static_t and server_t must match the engine layout");
#endif

// These members are at the same offset in every supported engine.
static_assert(offsetof(client_t, active) == 0 && offsetof(client_frame_t, entities) == 6120, "client_t must match the engine layout");

class engine_client
{
public:
	engine_client(const void* client, const client_layout_t& layout) : m_client(static_cast<const byte*>(client)), m_layout(&layout) {}

	explicit operator bool() const { return m_client != nullptr; }
	bool operator==(const engine_client& other) const { return m_client == other.m_client; }

	bool active() const { return read<qboolean>(offsetof(client_t, active)) != 0; }
	bool fakeclient() const { return read<qboolean>(m_layout->fakeclient) != 0; }
	bool lw() const { return read<int>(m_layout->lw) != 0; }
	bool lc() const { return read<int>(m_layout->lc) != 0; }
	edict_t* edict() const { return read<edict_t*>(m_layout->edict); }
	short lerp_msec() const { return read<short>(m_layout->lastcmd + offsetof(usercmd_t, lerp_msec)); }
	int incoming_acknowledged() const { return read<int>(offsetof(client_t, netchan) + offsetof(netchan_t, incoming_acknowledged)); }
	int outgoing_sequence() const { return read<int>(offsetof(client_t, netchan) + offsetof(netchan_t, outgoing_sequence)); }

	int num_entities(size_t frame) const { return *reinterpret_cast<const int*>(frame_ptr(frame) + offsetof(client_frame_t, entities)); }
	entity_state_t* entities(size_t frame) const { return *reinterpret_cast<entity_state_t* const*>(frame_ptr(frame) + m_layout->frame_entities); }

private:
	template <typename T>
	T read(size_t offset) const { return *reinterpret_cast<const T*>(m_client + offset); }
	const byte* frame_ptr(size_t frame) const { return read<const byte*>(m_layout->frames) + frame * m_layout->frame_size; }

	const byte* m_client;
	const client_layout_t* m_layout;
};
