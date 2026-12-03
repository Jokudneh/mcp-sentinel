// Copyright (c) 2026 ath engine team
#pragma once

#include "Containers/Array.h"

namespace ath
{
	constexpr uint32 NET_MTU = 1200;
	constexpr uint32 NET_HEADER_BYTES = 12;
	constexpr uint32 NET_MAX_PAYLOAD = NET_MTU - NET_HEADER_BYTES;
	constexpr uint32 NET_PROTOCOL_ID = 0x41544830u;
	constexpr uint32 NET_ACK_WINDOW = 32;
	constexpr uint32 NET_RESEND_TIMEOUT_MS = 180;
	constexpr uint32 NET_MAX_RESENDS = 6;
	constexpr uint32 NET_RELIABLE_RING = 256;

	enum class ENetPacketKind : uint8
	{
		Handshake = 1,
		Unreliable = 2,
		Reliable = 3,
		Ack = 4,
		Disconnect = 5,
	};

	// Wire layout, little endian: [u32 crc][u16 seq][u16 ack][u32 ackBits][u8 kind][u8 flags] = 14 bytes
	// before payload; the crc covers everything after itself and is seeded with NET_PROTOCOL_ID.
	struct FNetPacketHeader
	{
		uint16 Sequence;
		uint16 Ack;
		uint32 AckBits;
		ENetPacketKind Kind;
		uint8 Flags;
	};

	[[nodiscard]] constexpr bool SequenceGreaterThan(uint16 A, uint16 B)
	{
		return ((A > B) && (A - B <= 32768)) || ((A < B) && (B - A > 32768));
	}

	[[nodiscard]] constexpr bool SequenceLessThan(uint16 A, uint16 B) { return SequenceGreaterThan(B, A); }

	// Signed distance on the 16-bit sequence circle; positive when A is ahead of B.
	[[nodiscard]] constexpr int32 SequenceDiff(uint16 A, uint16 B)
	{
		return static_cast<int16>(static_cast<uint16>(A - B));
	}

	[[nodiscard]] uint32 Crc32(const void* Data, SIZE_T Size, uint32 Seed = 0);

	class FNetChannel
	{
	public:
		// Serializes into Out (capacity >= NET_MTU). Returns bytes written or a negative ERESULT.
		[[nodiscard]] int32 BuildPacket(ENetPacketKind Kind, const void* Payload, uint32 PayloadBytes, uint8* Out, uint32 OutCapacity, uint64 NowMs);
		[[nodiscard]] ERESULT ReceivePacket(const uint8* Data, uint32 Size, uint64 NowMs, TArray<uint8>& OutPayload);
		// Returns the next sequence that needs retransmission, or ERESULT_NOTFOUND when nothing is due.
		[[nodiscard]] int32 PollResend(uint64 NowMs, uint8* Out, uint32 OutCapacity);
		[[nodiscard]] uint32 GetLossPercent() const;
		[[nodiscard]] uint16 GetLocalSequence() const { return LocalSequence; }
		[[nodiscard]] uint16 GetRemoteSequence() const { return RemoteSequence; }

	private:
		struct FPending
		{
			uint16 Sequence = 0;
			uint16 Length = 0;
			uint64 LastSendMs = 0;
			uint8 Resends = 0;
			bool bActive = false;
			uint8 Data[NET_MTU];
		};

		uint16 LocalSequence = 0;
		// Starts one behind sequence 0 so the very first datagram counts as new rather than as a duplicate.
		uint16 RemoteSequence = 65535;
		uint32 RemoteAckBits = 0;
		uint32 Sent = 0;
		uint32 Resent = 0;
		FPending Ring[NET_RELIABLE_RING];
	};
}
