// Copyright (c) 2026 ath engine team
#include "NetChannel.h"

#include <cstring>

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		struct FCrcTable
		{
			uint32 Entries[256];
			constexpr FCrcTable() : Entries()
			{
				for (uint32 i = 0; i < 256; ++i)
				{
					uint32 C = i;
					for (int k = 0; k < 8; ++k)
					{
						C = (C & 1) ? (0xEDB88320u ^ (C >> 1)) : (C >> 1);
					}
					Entries[i] = C;
				}
			}
		};
		constexpr FCrcTable GCrcTable;

		ATH_FORCEINLINE void Put16(uint8* P, uint16 V) { P[0] = static_cast<uint8>(V); P[1] = static_cast<uint8>(V >> 8); }
		ATH_FORCEINLINE void Put32(uint8* P, uint32 V) { Put16(P, static_cast<uint16>(V)); Put16(P + 2, static_cast<uint16>(V >> 16)); }
		ATH_FORCEINLINE uint16 Get16(const uint8* P) { return static_cast<uint16>(P[0] | (P[1] << 8)); }
		ATH_FORCEINLINE uint32 Get32(const uint8* P) { return Get16(P) | (static_cast<uint32>(Get16(P + 2)) << 16); }

		constexpr uint32 WIRE_HEADER = 14;
	}

	uint32 Crc32(const void* Data, SIZE_T Size, uint32 Seed)
	{
		const uint8* P = static_cast<const uint8*>(Data);
		uint32 C = ~Seed;
		for (SIZE_T i = 0; i < Size; ++i)
		{
			C = GCrcTable.Entries[(C ^ P[i]) & 0xFF] ^ (C >> 8);
		}
		return ~C;
	}

	int32 FNetChannel::BuildPacket(ENetPacketKind Kind, const void* Payload, uint32 PayloadBytes, uint8* Out, uint32 OutCapacity, uint64 NowMs)
	{
		if (PayloadBytes > NET_MAX_PAYLOAD || OutCapacity < WIRE_HEADER + PayloadBytes)
		{
			return ERESULT_OVERFLOW;
		}
		if (Payload == nullptr && PayloadBytes != 0)
		{
			return ERESULT_INVALIDARG;
		}
		const uint16 Seq = LocalSequence++;
		Put16(Out + 4, Seq);
		Put16(Out + 6, RemoteSequence);
		Put32(Out + 8, RemoteAckBits);
		Out[12] = static_cast<uint8>(Kind);
		Out[13] = 0;
		if (PayloadBytes != 0)
		{
			std::memcpy(Out + WIRE_HEADER, Payload, PayloadBytes);
		}
		const uint32 Total = WIRE_HEADER + PayloadBytes;
		// The protocol id is folded into the CRC seed so stray datagrams from other protocols fail validation.
		Put32(Out, Crc32(Out + 4, Total - 4, NET_PROTOCOL_ID));

		if (Kind == ENetPacketKind::Reliable)
		{
			FPending& Slot = Ring[Seq % NET_RELIABLE_RING];
			if (Slot.bActive)
			{
				UE_LOG(LogNet, Warning, "reliable ring full: sequence %u overwrote %u", Seq, Slot.Sequence);
			}
			Slot.Sequence = Seq;
			Slot.Length = static_cast<uint16>(Total);
			Slot.LastSendMs = NowMs;
			Slot.Resends = 0;
			Slot.bActive = true;
			std::memcpy(Slot.Data, Out, Total);
		}
		++Sent;
		return static_cast<int32>(Total);
	}

	ERESULT FNetChannel::ReceivePacket(const uint8* Data, uint32 Size, uint64 NowMs, TArray<uint8>& OutPayload)
	{
		(void)NowMs;
		if (Data == nullptr || Size < WIRE_HEADER || Size > NET_MTU)
		{
			return ERESULT_INVALIDARG;
		}
		if (Get32(Data) != Crc32(Data + 4, Size - 4, NET_PROTOCOL_ID))
		{
			UE_LOG(LogNet, Verbose, "dropping %u byte datagram with bad crc", Size);
			return ERESULT_CORRUPT;
		}
		const uint16 Seq = Get16(Data + 4);
		const uint16 Ack = Get16(Data + 6);
		const uint32 AckBits = Get32(Data + 8);
		const ENetPacketKind Kind = static_cast<ENetPacketKind>(Data[12]);

		if (SequenceGreaterThan(Seq, RemoteSequence))
		{
			const uint32 Shift = static_cast<uint16>(Seq - RemoteSequence);
			RemoteAckBits = Shift >= NET_ACK_WINDOW ? 0u : (RemoteAckBits << Shift);
			if (Shift < NET_ACK_WINDOW)
			{
				RemoteAckBits |= 1u << (Shift - 1);
			}
			RemoteSequence = Seq;
		}
		else
		{
			const uint32 Back = static_cast<uint16>(RemoteSequence - Seq);
			if (Back == 0 || Back > NET_ACK_WINDOW)
			{
				return ERESULT_BUSY;
			}
			const uint32 Bit = 1u << (Back - 1);
			if (RemoteAckBits & Bit)
			{
				return ERESULT_BUSY;
			}
			RemoteAckBits |= Bit;
		}

		for (uint32 i = 0; i <= NET_ACK_WINDOW; ++i)
		{
			const bool bAcked = (i == 0) || ((AckBits >> (i - 1)) & 1u);
			if (!bAcked)
			{
				continue;
			}
			const uint16 Acked = static_cast<uint16>(Ack - i);
			FPending& Slot = Ring[Acked % NET_RELIABLE_RING];
			if (Slot.bActive && Slot.Sequence == Acked)
			{
				Slot.bActive = false;
			}
		}

		if (Kind == ENetPacketKind::Ack || Size == WIRE_HEADER)
		{
			OutPayload.Empty();
			return ERESULT_OK;
		}
		OutPayload.Empty();
		OutPayload.Append(Data + WIRE_HEADER, Size - WIRE_HEADER);
		return ERESULT_OK;
	}

	int32 FNetChannel::PollResend(uint64 NowMs, uint8* Out, uint32 OutCapacity)
	{
		for (FPending& Slot : Ring)
		{
			if (!Slot.bActive || NowMs - Slot.LastSendMs < NET_RESEND_TIMEOUT_MS)
			{
				continue;
			}
			if (Slot.Resends >= NET_MAX_RESENDS)
			{
				UE_LOG(LogNet, Warning, "reliable sequence %u abandoned after %u resends", Slot.Sequence, NET_MAX_RESENDS);
				Slot.bActive = false;
				return ERESULT_TIMEOUT;
			}
			if (OutCapacity < Slot.Length)
			{
				return ERESULT_OVERFLOW;
			}
			std::memcpy(Out, Slot.Data, Slot.Length);
			Slot.LastSendMs = NowMs;
			++Slot.Resends;
			++Resent;
			return Slot.Length;
		}
		return ERESULT_NOTFOUND;
	}

	uint32 FNetChannel::GetLossPercent() const
	{
		return Sent == 0 ? 0u : static_cast<uint32>((static_cast<uint64>(Resent) * 100u) / Sent);
	}
}
