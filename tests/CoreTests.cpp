// Copyright (c) 2026 ath engine team
#include "TestAssert.h"

#include <cstring>

#include "CoreMinimal.h"
#include "ChaosScene.h"
#include "Net/NetDriver.h"
#include "NetChannel.h"
#include "PakFile.h"
#include "PhysScene.h"
#include "AssetRegistry.h"
#include "Misc/AssertionMacros.h"

using namespace ath;

int RunStringTests();
int RunLevelTests();

namespace
{
	void TestNetRoundTrip()
	{
		FNetChannel Tx;
		FNetChannel Rx;
		uint8 Wire[NET_MTU];
		const uint8 Payload[5] = {1, 2, 3, 4, 5};
		const int32 Len = Tx.BuildPacket(ENetPacketKind::Reliable, Payload, 5, Wire, sizeof(Wire), 1000);
		EXPECT_EQ(Len, 19);
		TArray<uint8> Out;
		EXPECT_EQ(Rx.ReceivePacket(Wire, static_cast<uint32>(Len), 1005, Out), ERESULT_OK);
		EXPECT_EQ(Out.Num(), 5);
		EXPECT_EQ(Rx.ReceivePacket(Wire, static_cast<uint32>(Len), 1006, Out), ERESULT_BUSY);
		Wire[10] ^= 0x40;
		EXPECT_EQ(Rx.ReceivePacket(Wire, static_cast<uint32>(Len), 1010, Out), ERESULT_CORRUPT);
		uint8 Resend[NET_MTU];
		EXPECT_EQ(Tx.PollResend(1100, Resend, sizeof(Resend)), ERESULT_NOTFOUND);
		EXPECT_EQ(Tx.PollResend(1181, Resend, sizeof(Resend)), 19);
	}

	void TestNetAbandonAfterBudget()
	{
		FNetChannel Tx;
		uint8 Wire[NET_MTU];
		uint8 Resend[NET_MTU];
		const uint8 Payload[1] = {9};
		EXPECT_TRUE(Tx.BuildPacket(ENetPacketKind::Reliable, Payload, 1, Wire, sizeof(Wire), 0) > 0);
		uint64 Now = 0;
		for (uint32 i = 0; i < NET_MAX_RESENDS; ++i)
		{
			Now += NET_RESEND_TIMEOUT_MS;
			EXPECT_TRUE(Tx.PollResend(Now, Resend, sizeof(Resend)) > 0);
		}
		Now += NET_RESEND_TIMEOUT_MS;
		EXPECT_EQ(Tx.PollResend(Now, Resend, sizeof(Resend)), ERESULT_TIMEOUT);
		EXPECT_EQ(Tx.PollResend(Now + 1000, Resend, sizeof(Resend)), ERESULT_NOTFOUND);
		EXPECT_TRUE(Tx.GetLossPercent() > 0);
	}

	void TestSequenceMath()
	{
		EXPECT_TRUE(SequenceGreaterThan(2, 1));
		EXPECT_FALSE(SequenceGreaterThan(1, 2));
		EXPECT_TRUE(SequenceGreaterThan(0, 65535));
		EXPECT_TRUE(SequenceLessThan(65535, 0));
		EXPECT_EQ(SequenceDiff(3, 65534), 5);
		EXPECT_EQ(SequenceDiff(65534, 3), -5);
	}

	// Two drivers joined by in-memory queues; Deliver moves every queued datagram to the peer's inbox.
	struct FLoopbackTransport : public INetTransport
	{
		struct FDatagram
		{
			FNetEndpoint From;
			TArray<uint8> Bytes;
		};

		FNetEndpoint Self;
		FLoopbackTransport* Peer = nullptr;
		TArray<FDatagram*> Inbox;

		~FLoopbackTransport() override
		{
			for (FDatagram* D : Inbox) { delete D; }
		}

		int32 Send(const FNetEndpoint& To, const uint8* Data, uint32 Size) override
		{
			(void)To;
			FDatagram* D = new FDatagram();
			D->From = Self;
			D->Bytes.Append(Data, Size);
			Peer->Inbox.Add(D);
			return static_cast<int32>(Size);
		}

		int32 Receive(FNetEndpoint& From, uint8* Buffer, uint32 Capacity) override
		{
			if (Inbox.IsEmpty())
			{
				return 0;
			}
			FDatagram* D = Inbox[0];
			Inbox.RemoveAt(0);
			From = D->From;
			const uint32 N = static_cast<uint32>(D->Bytes.Num()) < Capacity ? static_cast<uint32>(D->Bytes.Num()) : Capacity;
			std::memcpy(Buffer, D->Bytes.GetData(), N);
			delete D;
			return static_cast<int32>(N);
		}
	};

	void TestNetDriverHandshake()
	{
		FLoopbackTransport ServerPipe;
		FLoopbackTransport ClientPipe;
		ServerPipe.Self = FNetEndpoint{0x7F000001u, 7777};
		ClientPipe.Self = FNetEndpoint{0x7F000001u, 50000};
		ServerPipe.Peer = &ClientPipe;
		ClientPipe.Peer = &ServerPipe;

		UNetDriver Server;
		UNetDriver Client;
		EXPECT_EQ(Server.Init(&ServerPipe, true, 1000), ERESULT_OK);
		EXPECT_EQ(Client.Init(&ClientPipe, false, 1000), ERESULT_OK);
		EXPECT_EQ(Client.Connect(ServerPipe.Self, 1000), ERESULT_OK);
		EXPECT_EQ(Client.Connect(ServerPipe.Self, 1001), ERESULT_BUSY);
		uint64 Now = 1000;
		for (int i = 0; i < 6; ++i)
		{
			Now += 10;
			Server.Tick(Now);
			Client.Tick(Now);
		}
		EXPECT_EQ(Server.GetConnectedCount(), 1u);
		EXPECT_EQ(Client.GetConnectedCount(), 1u);
		const char Hello[] = "hello";
		EXPECT_EQ(Client.SendReliable(1, Hello, sizeof(Hello), Now), ERESULT_OK);
		EXPECT_EQ(Client.SendReliable(99, Hello, sizeof(Hello), Now), ERESULT_NOTFOUND);
		Server.Tick(Now + 5);
		EXPECT_TRUE(Server.GetStats().PacketsIn >= 3);
		EXPECT_EQ(Server.GetStats().BadPackets, 0u);
		Server.Shutdown();
		Client.Shutdown();
	}

	void TestSolverSettles()
	{
		FChaosScene Scene;
		FRigidBody Floor;
		Floor.bStatic = true;
		Floor.Radius = 50.f;
		Floor.Layer = PHYS_LAYER_STATIC;
		Floor.Position = FVec3{0.f, -50.f, 0.f, 0.f};
		uint32 FloorIdx = 0;
		EXPECT_EQ(Scene.Spawn(Floor, FloorIdx), ERESULT_OK);
		FRigidBody Ball;
		Ball.Position = FVec3{0.f, 3.f, 0.f, 0.f};
		uint32 BallIdx = 0;
		EXPECT_EQ(Scene.Spawn(Ball, BallIdx), ERESULT_OK);
		for (int32 i = 0; i < 600; ++i)
		{
			Scene.Simulate(1.0f / 120.0f);
		}
		EXPECT_TRUE(Scene.GetBody(BallIdx)->Position.Y > -0.1f);
		EXPECT_TRUE(Scene.GetBody(BallIdx)->Position.Y < 1.0f);
		FPhysEvent Events[16];
		EXPECT_TRUE(Scene.DrainEvents(Events, 16) > 0);
	}

	void TestRaycastAgreesAcrossScenes()
	{
		FPhysScene Reference;
		FChaosScene Chaos;
		FRigidBody Target;
		Target.bStatic = true;
		Target.Radius = 1.f;
		Target.Position = FVec3{0.f, 0.f, 10.f, 0.f};
		uint32 A = 0;
		uint32 B = 0;
		EXPECT_EQ(Reference.Spawn(Target, A), ERESULT_OK);
		EXPECT_EQ(Chaos.Spawn(Target, B), ERESULT_OK);
		FRayHit HitA;
		FRayHit HitB;
		const FVec3 Origin{0.f, 0.f, 0.f, 0.f};
		const FVec3 Dir{0.f, 0.f, 1.f, 0.f};
		EXPECT_TRUE(Reference.Raycast(Origin, Dir, 100.f, 0xFFFFFFFFu, HitA));
		EXPECT_TRUE(Chaos.Raycast(Origin, Dir, 100.f, 0xFFFFFFFFu, HitB));
		EXPECT_NEAR(HitA.Distance, 9.0, 1e-4);
		EXPECT_NEAR(HitA.Distance, HitB.Distance, 1e-6);
		EXPECT_FALSE(Reference.Raycast(Origin, Dir, 5.f, 0xFFFFFFFFu, HitA));
		EXPECT_FALSE(Reference.Raycast(Origin, Dir, 100.f, 0u, HitA));
	}

	void TestLayerMatrix()
	{
		FPhysScene Scene;
		EXPECT_TRUE(Scene.DoLayersCollide(PHYS_LAYER_DYNAMIC, PHYS_LAYER_STATIC));
		EXPECT_FALSE(Scene.DoLayersCollide(PHYS_LAYER_TRIGGER, PHYS_LAYER_TRIGGER));
		Scene.SetLayerCollision(PHYS_LAYER_DYNAMIC, PHYS_LAYER_CHARACTER, false);
		EXPECT_FALSE(Scene.DoLayersCollide(PHYS_LAYER_CHARACTER, PHYS_LAYER_DYNAMIC));
		Scene.SetLayerCollision(PHYS_LAYER_DYNAMIC, PHYS_LAYER_CHARACTER, true);
		EXPECT_TRUE(Scene.DoLayersCollide(PHYS_LAYER_CHARACTER, PHYS_LAYER_DYNAMIC));
	}

	void TestAssetRegistryRoundTrip()
	{
		FAssetRegistry Registry;
		EXPECT_EQ(Registry.Add("Content/A/one.uasset", 1, 1000, 0xAAAA), ERESULT_OK);
		EXPECT_EQ(Registry.Add("Content/A/two.uasset", 2, 2000, 0xBBBB), ERESULT_OK);
		EXPECT_EQ(Registry.Add("Content/B/three.ubulk", 1, 3000, 0xCCCC), ERESULT_OK);
		EXPECT_EQ(Registry.Add("", 1, 1, 1), ERESULT_INVALIDARG);
		Registry.Publish();
		EXPECT_EQ(Registry.Num(), 3u);
		EXPECT_EQ(Registry.CountByClass(1), 2u);
		EXPECT_TRUE(Registry.Find("content/a/ONE.uasset") != nullptr);
		EXPECT_TRUE(Registry.Find("content/missing") == nullptr);
		EXPECT_EQ(Registry.GetTotalBytes(), 6000u);

		TArray<uint8> Blob;
		EXPECT_EQ(Registry.Serialize(Blob), ERESULT_OK);
		FAssetRegistry Loaded;
		EXPECT_EQ(Loaded.Load(Blob.GetData(), static_cast<uint32>(Blob.Num())), ERESULT_OK);
		EXPECT_EQ(Loaded.Num(), 3u);
		EXPECT_TRUE(Loaded.Find("content/b/three.ubulk") != nullptr);
		Blob[Blob.Num() - 1] ^= 0xFF;
		FAssetRegistry Corrupt;
		EXPECT_EQ(Corrupt.Load(Blob.GetData(), static_cast<uint32>(Blob.Num())), ERESULT_CORRUPT);
		EXPECT_EQ(Corrupt.Num(), 0u);
	}

	void TestPakRejectsMissingFile()
	{
		FPakFile Pak;
		EXPECT_EQ(Pak.Mount("this/path/does/not/exist.pak"), ERESULT_NOTFOUND);
		EXPECT_FALSE(Pak.IsMounted());
		EXPECT_EQ(Pak.Mount(nullptr), ERESULT_INVALIDARG);
		EXPECT_TRUE(Pak.FindEntry("anything") == nullptr);
	}

	void TestAssertionRing()
	{
		ResetEnsureState();
		EXPECT_EQ(GetEnsureFireCount(), 0u);
		ensure(1 + 1 == 3);
		EXPECT_EQ(GetEnsureFireCount(), 1u);
		FAssertRecord Records[4];
		const uint32 N = GetRecentAssertRecords(Records, 4);
		EXPECT_TRUE(N >= 1);
		EXPECT_EQ(Records[0].Kind, EAssertKind::Ensure);
		EXPECT_TRUE(ensureMsgf(true, "never fires"));
		EXPECT_EQ(GetEnsureFireCount(), 1u);
	}
}

int main()
{
	RunStringTests();
	RunLevelTests();
	RUN_SUITE(TestNetRoundTrip);
	RUN_SUITE(TestNetAbandonAfterBudget);
	RUN_SUITE(TestSequenceMath);
	RUN_SUITE(TestNetDriverHandshake);
	RUN_SUITE(TestSolverSettles);
	RUN_SUITE(TestRaycastAgreesAcrossScenes);
	RUN_SUITE(TestLayerMatrix);
	RUN_SUITE(TestAssetRegistryRoundTrip);
	RUN_SUITE(TestPakRejectsMissingFile);
	RUN_SUITE(TestAssertionRing);
	return TEST_MAIN_RETURN();
}
