// Copyright (c) 2026 ath engine team
#pragma once

#include "NetChannel.h"
#include "UObject/Object.h"

namespace ath
{
	struct FNetEndpoint
	{
		uint32 Address = 0;
		uint16 Port = 0;

		friend bool operator==(const FNetEndpoint& A, const FNetEndpoint& B) { return A.Address == B.Address && A.Port == B.Port; }
	};

	// Datagram transport supplied by the platform layer (UDP socket) or by tests (in-memory pipe).
	// Send returns bytes sent or a negative ERESULT; Receive returns 0 when nothing is queued.
	class INetTransport
	{
	public:
		virtual ~INetTransport() = default;
		[[nodiscard]] virtual int32 Send(const FNetEndpoint& To, const uint8* Data, uint32 Size) = 0;
		[[nodiscard]] virtual int32 Receive(FNetEndpoint& From, uint8* Buffer, uint32 Capacity) = 0;
	};

	enum class EConnectionState : uint8
	{
		Closed,
		Handshaking,
		Connected,
		Closing,
	};

	struct FNetConnection
	{
		FNetEndpoint Endpoint;
		FNetChannel Channel;
		EConnectionState State = EConnectionState::Closed;
		uint32 Cookie = 0;
		uint32 NetId = 0;
		uint32 RttMs = 0;
		uint64 LastReceiveMs = 0;
		uint64 LastSendMs = 0;
		uint64 ConnectStartMs = 0;
		uint32 BytesSentInWindow = 0;
		uint64 WindowStartMs = 0;
	};

	struct FNetDriverStats
	{
		uint64 PacketsIn = 0;
		uint64 PacketsOut = 0;
		uint64 BytesIn = 0;
		uint64 BytesOut = 0;
		uint32 BadPackets = 0;
		uint32 TimedOutConnections = 0;
		uint32 ThrottledSends = 0;
	};

	// Server accepts connections through a stateless cookie handshake; clients initiate with Connect.
	// Timeouts and rates mirror [/Script/NetCore.NetDriverSettings] in BaseEngine.ini.
	class UNetDriver : public UObject
	{
	public:
		static constexpr uint32 MAX_CONNECTIONS = 128;
		static constexpr uint32 INITIAL_CONNECT_TIMEOUT_MS = 30000;
		static constexpr uint32 CONNECTION_TIMEOUT_MS = 45000;
		static constexpr uint32 KEEP_ALIVE_MS = 200;
		static constexpr uint32 MAX_CLIENT_RATE_BYTES_PER_SEC = 100000;
		static constexpr uint32 SECRET_ROTATE_MS = 30000;

		~UNetDriver() override;

		[[nodiscard]] ERESULT Init(INetTransport* InTransport, bool bInServer, uint64 NowMs);
		void Shutdown();
		void Tick(uint64 NowMs);

		[[nodiscard]] ERESULT Connect(const FNetEndpoint& Server, uint64 NowMs);
		[[nodiscard]] ERESULT SendReliable(uint32 NetId, const void* Payload, uint32 Bytes, uint64 NowMs);
		[[nodiscard]] ERESULT Broadcast(const void* Payload, uint32 Bytes, uint64 NowMs);
		void Disconnect(uint32 NetId, uint64 NowMs);

		[[nodiscard]] uint32 GetConnectionCount() const { return static_cast<uint32>(Connections.Num()); }
		[[nodiscard]] uint32 GetConnectedCount() const;
		[[nodiscard]] const FNetDriverStats& GetStats() const { return Stats; }
		[[nodiscard]] bool IsServer() const { return bServer; }

	private:
		[[nodiscard]] FNetConnection* FindByEndpoint(const FNetEndpoint& Endpoint) const;
		[[nodiscard]] FNetConnection* FindByNetId(uint32 NetId) const;
		[[nodiscard]] uint32 MakeCookie(const FNetEndpoint& Endpoint, uint64 NowMs) const;
		void HandleDatagram(const FNetEndpoint& From, const uint8* Data, uint32 Size, uint64 NowMs);
		void SendRaw(FNetConnection& Conn, ENetPacketKind Kind, const void* Payload, uint32 Bytes, uint64 NowMs);
		void DropConnection(int32 Index);

		INetTransport* Transport = nullptr;
		TArray<FNetConnection*> Connections;
		FNetDriverStats Stats;
		uint64 SecretSeed = 0;
		uint32 NextNetId = 1;
		bool bServer = false;
	};
}
