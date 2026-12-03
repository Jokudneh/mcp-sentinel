// Copyright (c) 2026 ath engine team
#include "Net/NetDriver.h"

#include <cstring>
#include <memory>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		constexpr uint32 RECV_BUFFER_BYTES = NET_MTU;
		constexpr uint32 MAX_DATAGRAMS_PER_TICK = 256;
		constexpr uint32 BANDWIDTH_WINDOW_MS = 1000;
		constexpr uint32 COOKIE_BYTES = 4;

		void Put32(uint8* P, uint32 V)
		{
			P[0] = static_cast<uint8>(V);
			P[1] = static_cast<uint8>(V >> 8);
			P[2] = static_cast<uint8>(V >> 16);
			P[3] = static_cast<uint8>(V >> 24);
		}

		uint32 Get32(const uint8* P)
		{
			return static_cast<uint32>(P[0]) | (static_cast<uint32>(P[1]) << 8) | (static_cast<uint32>(P[2]) << 16) | (static_cast<uint32>(P[3]) << 24);
		}
	}

	UNetDriver::~UNetDriver()
	{
		Shutdown();
	}

	ERESULT UNetDriver::Init(INetTransport* InTransport, bool bInServer, uint64 NowMs)
	{
		if (InTransport == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		Transport = InTransport;
		bServer = bInServer;
		SecretSeed = NowMs ^ 0x9E3779B97F4A7C15ull;
		const ERESULT R = Connections.Reserve(bInServer ? MAX_CONNECTIONS : 1);
		if (Failed(R))
		{
			return R;
		}
		UE_LOG(LogNet, Log, "net driver up as %s, mtu %u", bInServer ? "server" : "client", NET_MTU);
		return ERESULT_OK;
	}

	void UNetDriver::Shutdown()
	{
		for (FNetConnection* C : Connections)
		{
			delete C;
		}
		Connections.Reset();
		Transport = nullptr;
	}

	uint32 UNetDriver::GetConnectedCount() const
	{
		uint32 N = 0;
		for (const FNetConnection* C : Connections)
		{
			N += C->State == EConnectionState::Connected ? 1u : 0u;
		}
		return N;
	}

	FNetConnection* UNetDriver::FindByEndpoint(const FNetEndpoint& Endpoint) const
	{
		for (FNetConnection* C : Connections)
		{
			if (C->Endpoint == Endpoint)
			{
				return C;
			}
		}
		return nullptr;
	}

	FNetConnection* UNetDriver::FindByNetId(uint32 NetId) const
	{
		for (FNetConnection* C : Connections)
		{
			if (C->NetId == NetId)
			{
				return C;
			}
		}
		return nullptr;
	}

	// The cookie binds the handshake to the sender's address and a secret that rotates every 30 s, so a spoofed
	// source cannot complete the handshake and the server holds no state for half-open attempts.
	uint32 UNetDriver::MakeCookie(const FNetEndpoint& Endpoint, uint64 NowMs) const
	{
		struct FInput
		{
			uint64 Seed;
			uint64 Epoch;
			uint32 Address;
			uint16 Port;
			uint16 Pad;
		} Input{SecretSeed, NowMs / SECRET_ROTATE_MS, Endpoint.Address, Endpoint.Port, 0};
		return HashBytes32(&Input, sizeof(Input));
	}

	void UNetDriver::SendRaw(FNetConnection& Conn, ENetPacketKind Kind, const void* Payload, uint32 Bytes, uint64 NowMs)
	{
		if (NowMs - Conn.WindowStartMs >= BANDWIDTH_WINDOW_MS)
		{
			Conn.WindowStartMs = NowMs;
			Conn.BytesSentInWindow = 0;
		}
		if (Kind != ENetPacketKind::Handshake && Conn.BytesSentInWindow + Bytes > MAX_CLIENT_RATE_BYTES_PER_SEC)
		{
			++Stats.ThrottledSends;
			return;
		}
		uint8 Wire[NET_MTU];
		const int32 Len = Conn.Channel.BuildPacket(Kind, Payload, Bytes, Wire, sizeof(Wire), NowMs);
		if (Len < 0)
		{
			UE_LOG(LogNet, Warning, "BuildPacket failed with %d for %u payload bytes", Len, Bytes);
			return;
		}
		if (Transport->Send(Conn.Endpoint, Wire, static_cast<uint32>(Len)) >= 0)
		{
			++Stats.PacketsOut;
			Stats.BytesOut += static_cast<uint64>(Len);
			Conn.BytesSentInWindow += static_cast<uint32>(Len);
			Conn.LastSendMs = NowMs;
		}
	}

	ERESULT UNetDriver::Connect(const FNetEndpoint& Server, uint64 NowMs)
	{
		if (bServer || Transport == nullptr)
		{
			return ERESULT_FAIL;
		}
		if (FindByEndpoint(Server) != nullptr)
		{
			return ERESULT_BUSY;
		}
		FNetConnection* C = new FNetConnection();
		C->Endpoint = Server;
		C->State = EConnectionState::Handshaking;
		C->ConnectStartMs = NowMs;
		C->LastReceiveMs = NowMs;
		C->NetId = NextNetId++;
		Connections.Add(C);
		uint8 Zero[COOKIE_BYTES] = {};
		SendRaw(*C, ENetPacketKind::Handshake, Zero, sizeof(Zero), NowMs);
		return ERESULT_OK;
	}

	void UNetDriver::HandleDatagram(const FNetEndpoint& From, const uint8* Data, uint32 Size, uint64 NowMs)
	{
		FNetConnection* Conn = FindByEndpoint(From);
		const bool bNew = Conn == nullptr;
		// A channel holds a 256 slot resend ring (about 300 KB), so the throwaway one for unknown senders is heap allocated.
		std::unique_ptr<FNetChannel> Scratch;
		if (bNew)
		{
			Scratch = std::make_unique<FNetChannel>();
		}
		TArray<uint8> Payload;
		FNetChannel& Channel = bNew ? *Scratch : Conn->Channel;
		const ERESULT R = Channel.ReceivePacket(Data, Size, NowMs, Payload);
		if (Failed(R) && R != ERESULT_BUSY)
		{
			++Stats.BadPackets;
			return;
		}
		++Stats.PacketsIn;
		Stats.BytesIn += Size;
		const ENetPacketKind Kind = static_cast<ENetPacketKind>(Data[12]);

		if (bNew)
		{
			// Only a handshake may create state, and only on a server that still has room.
			if (!bServer || Kind != ENetPacketKind::Handshake || Connections.Num() >= static_cast<int32>(MAX_CONNECTIONS))
			{
				return;
			}
			const uint32 Cookie = MakeCookie(From, NowMs);
			if (Payload.Num() >= static_cast<int32>(COOKIE_BYTES) && Get32(Payload.GetData()) == Cookie)
			{
				Conn = new FNetConnection();
				Conn->Endpoint = From;
				Conn->State = EConnectionState::Connected;
				Conn->NetId = NextNetId++;
				Conn->ConnectStartMs = NowMs;
				Conn->LastReceiveMs = NowMs;
				Connections.Add(Conn);
				UE_LOG(LogNet, Log, "client %u accepted from %08X:%u", Conn->NetId, From.Address, From.Port);
				SendRaw(*Conn, ENetPacketKind::Handshake, &Cookie, sizeof(Cookie), NowMs);
			}
			else
			{
				auto Stateless = std::make_unique<FNetConnection>();
				Stateless->Endpoint = From;
				uint8 Out[COOKIE_BYTES];
				Put32(Out, Cookie);
				SendRaw(*Stateless, ENetPacketKind::Handshake, Out, sizeof(Out), NowMs);
			}
			return;
		}

		Conn->LastReceiveMs = NowMs;
		if (Kind == ENetPacketKind::Handshake && Conn->State == EConnectionState::Handshaking && Payload.Num() >= static_cast<int32>(COOKIE_BYTES))
		{
			Conn->Cookie = Get32(Payload.GetData());
			uint8 Echo[COOKIE_BYTES];
			Put32(Echo, Conn->Cookie);
			Conn->State = EConnectionState::Connected;
			SendRaw(*Conn, ENetPacketKind::Handshake, Echo, sizeof(Echo), NowMs);
		}
		else if (Kind == ENetPacketKind::Disconnect)
		{
			Conn->State = EConnectionState::Closing;
		}
	}

	ERESULT UNetDriver::SendReliable(uint32 NetId, const void* Payload, uint32 Bytes, uint64 NowMs)
	{
		FNetConnection* C = FindByNetId(NetId);
		if (C == nullptr)
		{
			return ERESULT_NOTFOUND;
		}
		if (C->State != EConnectionState::Connected)
		{
			return ERESULT_BUSY;
		}
		if (Bytes > NET_MAX_PAYLOAD)
		{
			return ERESULT_OVERFLOW;
		}
		SendRaw(*C, ENetPacketKind::Reliable, Payload, Bytes, NowMs);
		return ERESULT_OK;
	}

	ERESULT UNetDriver::Broadcast(const void* Payload, uint32 Bytes, uint64 NowMs)
	{
		if (!bServer)
		{
			return ERESULT_FAIL;
		}
		for (FNetConnection* C : Connections)
		{
			if (C->State == EConnectionState::Connected)
			{
				SendRaw(*C, ENetPacketKind::Unreliable, Payload, Bytes, NowMs);
			}
		}
		return ERESULT_OK;
	}

	void UNetDriver::Disconnect(uint32 NetId, uint64 NowMs)
	{
		FNetConnection* C = FindByNetId(NetId);
		if (C != nullptr && C->State != EConnectionState::Closed)
		{
			SendRaw(*C, ENetPacketKind::Disconnect, nullptr, 0, NowMs);
			C->State = EConnectionState::Closing;
		}
	}

	void UNetDriver::DropConnection(int32 Index)
	{
		delete Connections[Index];
		Connections.RemoveAtSwap(Index);
	}

	void UNetDriver::Tick(uint64 NowMs)
	{
		if (Transport == nullptr)
		{
			return;
		}
		uint8 Buffer[RECV_BUFFER_BYTES];
		for (uint32 n = 0; n < MAX_DATAGRAMS_PER_TICK; ++n)
		{
			FNetEndpoint From;
			const int32 Got = Transport->Receive(From, Buffer, sizeof(Buffer));
			if (Got <= 0)
			{
				break;
			}
			HandleDatagram(From, Buffer, static_cast<uint32>(Got), NowMs);
		}

		for (int32 i = Connections.Num() - 1; i >= 0; --i)
		{
			FNetConnection& C = *Connections[i];
			const uint64 Idle = NowMs - C.LastReceiveMs;
			const uint32 Limit = C.State == EConnectionState::Handshaking ? INITIAL_CONNECT_TIMEOUT_MS : CONNECTION_TIMEOUT_MS;
			if (C.State == EConnectionState::Closing || Idle > Limit)
			{
				if (C.State != EConnectionState::Closing)
				{
					++Stats.TimedOutConnections;
					UE_LOG(LogNet, Warning, "connection %u timed out after %llu ms", C.NetId, Idle);
				}
				DropConnection(i);
				continue;
			}
			uint8 Resend[NET_MTU];
			for (uint32 guard = 0; guard < 8; ++guard)
			{
				const int32 Len = C.Channel.PollResend(NowMs, Resend, sizeof(Resend));
				if (Len <= 0)
				{
					break;
				}
				if (Transport->Send(C.Endpoint, Resend, static_cast<uint32>(Len)) >= 0)
				{
					++Stats.PacketsOut;
					Stats.BytesOut += static_cast<uint64>(Len);
				}
			}
			if (C.State == EConnectionState::Connected && NowMs - C.LastSendMs >= KEEP_ALIVE_MS)
			{
				SendRaw(C, ENetPacketKind::Ack, nullptr, 0, NowMs);
			}
		}
	}
}
