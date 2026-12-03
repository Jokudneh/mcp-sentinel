// Copyright (c) 2026 ath engine team
#include "TestAssert.h"

#include <cstring>

#include "CoreMinimal.h"

using namespace ath;

namespace
{
	void TestAppendBasics()
	{
		FString S;
		EXPECT_TRUE(S.IsEmpty());
		EXPECT_EQ(S.Len(), 0u);
		EXPECT_EQ(std::strcmp(*S, ""), 0);
		S.Append("build", 5);
		S.AppendChar(' ');
		S.Append("41.30", 5);
		EXPECT_EQ(S.Len(), 11u);
		EXPECT_EQ(std::strcmp(*S, "build 41.30"), 0);
		// The terminator must always be present so the buffer is a valid C string.
		EXPECT_EQ((*S)[S.Len()], '\0');
	}

	void TestAppendSelfAlias()
	{
		FString S("abc");
		S.Append(*S, S.Len());
		EXPECT_EQ(std::strcmp(*S, "abcabc"), 0);
		S.Append(*S, 2);
		EXPECT_EQ(std::strcmp(*S, "abcabcab"), 0);
		for (int i = 0; i < 6; ++i)
		{
			S.Append(*S, S.Len());
		}
		EXPECT_EQ(S.Len(), 8u * 64u);
	}

	void TestAppendfSmall()
	{
		FString S;
		const int32 N = S.Appendf("%d.%d-%s", 41, 30, "beta");
		EXPECT_EQ(N, 10);
		EXPECT_EQ(std::strcmp(*S, "41.30-beta"), 0);
		EXPECT_EQ(S.Appendf("%s", ""), 0);
		EXPECT_EQ(S.Len(), 10u);
	}

	void TestAppendfLarge()
	{
		FString S;
		const int32 N = S.Appendf("%3000s", "x");
		EXPECT_EQ(N, 3000);
		EXPECT_EQ(S.Len(), 3000u);
		EXPECT_EQ((*S)[2999], 'x');
		EXPECT_EQ((*S)[0], ' ');
		// Output beyond one MiB is clamped rather than failing.
		FString Big;
		const int32 Clamped = Big.Appendf("%2097152s", "y");
		EXPECT_EQ(Clamped, 1048576);
		EXPECT_EQ(Big.Len(), 1048576u);
	}

	void TestAppendfNull()
	{
		FString S;
		EXPECT_EQ(S.Appendf(nullptr), ERESULT_INVALIDARG);
		EXPECT_TRUE(S.IsEmpty());
	}

	void TestFindAndStartsWith()
	{
		FString S("alpha/beta/gamma");
		EXPECT_EQ(S.Find("beta"), 6);
		EXPECT_EQ(S.Find("gamma"), 11);
		EXPECT_EQ(S.Find("delta"), -1);
		EXPECT_EQ(S.Find("a", 1), 4);
		EXPECT_EQ(S.Find("a", 100), -1);
		EXPECT_TRUE(S.StartsWith("alpha"));
		EXPECT_FALSE(S.StartsWith("beta"));
		EXPECT_FALSE(S.StartsWith(nullptr));
		EXPECT_TRUE(S.Contains("/gam"));
		EXPECT_FALSE(FString().Contains("x"));
	}

	void TestLowerAndCompare()
	{
		FString A("Content/Hero/MESH.uasset");
		FString B("content/hero/mesh.uasset");
		EXPECT_FALSE(A == B);
		A.ToLowerInline();
		EXPECT_TRUE(A == B);
		EXPECT_FALSE(A != B);
		EXPECT_EQ(A.Hash(), B.Hash());
		FString C("content/hero/mesh.uexp");
		EXPECT_TRUE(A != C);
		EXPECT_NE(A.Hash(), C.Hash());
	}

	void TestHashStability()
	{
		// Known vectors for Murmur3 x86_32 with seed 0, guarding against accidental constant edits.
		EXPECT_EQ(HashBytes32("", 0, 0), 0u);
		EXPECT_EQ(HashBytes32("a", 1, 0), 0x3C2569B2u);
		EXPECT_EQ(HashBytes32("abc", 3, 0), 0xB3DD93FAu);
		EXPECT_EQ(HashBytes32("The quick brown fox jumps over the lazy dog", 43, 0), 0x2E4FF723u);
		EXPECT_NE(HashBytes32("abc", 3, 1), HashBytes32("abc", 3, 0));
		EXPECT_NE(HashBytes64("abc", 3), HashBytes64("abd", 3));
		EXPECT_EQ(HashBytes64("abc", 3), HashBytes64("abc", 3));
		EXPECT_EQ(HashCString("abc"), HashBytes32("abc", 3));
	}

	void TestHashDistribution()
	{
		// 4096 sequential keys hashed into 256 buckets; a healthy hash keeps every bucket within 3x of the mean.
		uint32 Buckets[256] = {};
		for (uint32 i = 0; i < 4096; ++i)
		{
			FString Key;
			Key.Appendf("asset_%05u.uasset", i);
			++Buckets[Key.Hash() & 255];
		}
		uint32 Max = 0;
		uint32 Min = 0xFFFFFFFFu;
		for (const uint32 B : Buckets)
		{
			Max = B > Max ? B : Max;
			Min = B < Min ? B : Min;
		}
		EXPECT_TRUE(Max <= 48);
		EXPECT_TRUE(Min >= 2);
	}

	void TestReserveAndReset()
	{
		FString S;
		EXPECT_EQ(S.Reserve(1024), ERESULT_OK);
		const uint32 Before = static_cast<uint32>(S.GetCharArray().GetSlack());
		EXPECT_TRUE(Before >= 1025);
		for (int i = 0; i < 1024; ++i)
		{
			S.AppendChar(static_cast<char>('a' + (i % 26)));
		}
		EXPECT_EQ(S.Len(), 1024u);
		S.Reset();
		EXPECT_TRUE(S.IsEmpty());
		EXPECT_EQ(S.GetCharArray().Num(), 0);
	}

	void TestCopyAndMove()
	{
		FString A("original");
		FString B(A);
		B.AppendChar('!');
		EXPECT_EQ(std::strcmp(*A, "original"), 0);
		EXPECT_EQ(std::strcmp(*B, "original!"), 0);
		FString C(std::move(B));
		EXPECT_EQ(std::strcmp(*C, "original!"), 0);
		FString D;
		D = C;
		EXPECT_TRUE(D == C);
		D.Append(C);
		EXPECT_EQ(D.Len(), 18u);
	}

	void TestAlignHelpers()
	{
		EXPECT_EQ(AlignUp(0, 16), 0u);
		EXPECT_EQ(AlignUp(1, 16), 16u);
		EXPECT_EQ(AlignUp(4097, 4096), 8192u);
		EXPECT_EQ(AlignDown(4097, 4096), 4096u);
		EXPECT_TRUE(IsPowerOfTwo(4096));
		EXPECT_FALSE(IsPowerOfTwo(0));
		EXPECT_FALSE(IsPowerOfTwo(24));
		uint64 Out = 0;
		EXPECT_TRUE(AlignUpChecked(100, 64, Out));
		EXPECT_EQ(Out, 128u);
		EXPECT_FALSE(AlignUpChecked(UINT64_MAX - 3, 4096, Out));
		EXPECT_FALSE(AlignUpChecked(100, 24, Out));
	}

	void TestArrayContract()
	{
		TArray<int32> A;
		for (int32 i = 0; i < 100; ++i)
		{
			A.Add(i);
		}
		EXPECT_EQ(A.Num(), 100);
		A.RemoveAt(10);
		EXPECT_EQ(A[10], 11);
		A.RemoveAtSwap(0);
		EXPECT_EQ(A[0], 99);
		EXPECT_EQ(A.Num(), 98);
		TArray<int32> Copy = A;
		Copy.Add(5);
		EXPECT_EQ(A.Num(), 98);
		EXPECT_EQ(Copy.Num(), 99);
		EXPECT_EQ(A.Reserve(UINT32_MAX), ERESULT_OVERFLOW);
	}
}

int RunStringTests()
{
	RUN_SUITE(TestAppendBasics);
	RUN_SUITE(TestAppendSelfAlias);
	RUN_SUITE(TestAppendfSmall);
	RUN_SUITE(TestAppendfLarge);
	RUN_SUITE(TestAppendfNull);
	RUN_SUITE(TestFindAndStartsWith);
	RUN_SUITE(TestLowerAndCompare);
	RUN_SUITE(TestHashStability);
	RUN_SUITE(TestHashDistribution);
	RUN_SUITE(TestReserveAndReset);
	RUN_SUITE(TestCopyAndMove);
	RUN_SUITE(TestAlignHelpers);
	RUN_SUITE(TestArrayContract);
	return ath::test::GFailures;
}
