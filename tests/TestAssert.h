// Copyright (c) 2026 ath engine team
#pragma once

#include <cstdio>
#include <cstdlib>

// Tiny in-tree assertion layer. Failures are counted and printed with file and line; the test binary's
// exit code is the failure count capped at 1, so ctest reports it without further plumbing.
namespace ath::test
{
	inline int GFailures = 0;
	inline int GChecks = 0;
	inline const char* GCurrentSuite = "";

	inline void BeginSuite(const char* Name)
	{
		GCurrentSuite = Name;
		std::printf("[suite] %s\n", Name);
	}

	inline void EndSuite(const char* Name, int FailuresBefore)
	{
		std::printf("[done ] %s: %s\n", Name, GFailures == FailuresBefore ? "ok" : "FAILED");
	}
}

#define EXPECT_TRUE(expr) \
	do { \
		++::ath::test::GChecks; \
		if (!(expr)) { ++::ath::test::GFailures; std::fprintf(stderr, "%s:%d [%s] EXPECT_TRUE(%s)\n", __FILE__, __LINE__, ::ath::test::GCurrentSuite, #expr); } \
	} while (0)

#define EXPECT_FALSE(expr) EXPECT_TRUE(!(expr))

#define EXPECT_EQ(a, b) \
	do { \
		++::ath::test::GChecks; \
		if (!((a) == (b))) { ++::ath::test::GFailures; std::fprintf(stderr, "%s:%d [%s] EXPECT_EQ(%s, %s)\n", __FILE__, __LINE__, ::ath::test::GCurrentSuite, #a, #b); } \
	} while (0)

#define EXPECT_NE(a, b) \
	do { \
		++::ath::test::GChecks; \
		if ((a) == (b)) { ++::ath::test::GFailures; std::fprintf(stderr, "%s:%d [%s] EXPECT_NE(%s, %s)\n", __FILE__, __LINE__, ::ath::test::GCurrentSuite, #a, #b); } \
	} while (0)

#define EXPECT_NEAR(a, b, tol) \
	do { \
		++::ath::test::GChecks; \
		const double Diff_ = static_cast<double>(a) - static_cast<double>(b); \
		if (Diff_ > (tol) || Diff_ < -(tol)) { ++::ath::test::GFailures; std::fprintf(stderr, "%s:%d [%s] EXPECT_NEAR(%s, %s, %s)\n", __FILE__, __LINE__, ::ath::test::GCurrentSuite, #a, #b, #tol); } \
	} while (0)

#define RUN_SUITE(fn) \
	do { \
		const int Before_ = ::ath::test::GFailures; \
		::ath::test::BeginSuite(#fn); \
		fn(); \
		::ath::test::EndSuite(#fn, Before_); \
	} while (0)

#define TEST_MAIN_RETURN() \
	(std::printf("%d checks, %d failures\n", ::ath::test::GChecks, ::ath::test::GFailures), ::ath::test::GFailures == 0 ? 0 : 1)
