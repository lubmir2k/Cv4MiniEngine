// Checks the Apple stand-ins in AppleCompat/include. Exits non-zero on the first failure.
#include <generator>
#include <immintrin.h>

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); return 1; } } while (0)

struct Update { int a; std::vector<int> v; };

static std::generator<Update> updates(int& destroyed)
{
	struct Guard { int& d; ~Guard() { ++d; } } guard{ destroyed };
	Update kept{ 7, { 1, 2 } };
	co_yield { 1, { 5 } };
	co_yield kept;
	co_yield { kept.a, kept.v }; // unchanged by a consumer that moved from the previous one
}
static std::generator<int> none() { co_return; }

int main()
{
	int destroyed = 0;
	std::string seen;
	for (auto&& u : updates(destroyed))
	{
		Update mine = std::move(u);
		seen += std::to_string(mine.a) + ":" + std::to_string(mine.v.size()) + " ";
	}
	CHECK(seen == "1:1 7:2 7:2 ");
	CHECK(destroyed == 1);
	for (auto&& u : updates(destroyed)) { (void)u; break; } // abandoned early
	CHECK(destroyed == 2);
	for (int i : none()) { (void)i; CHECK(false); }

	std::vector<int> v{ 10, 20, 30 };
	std::ptrdiff_t indexSum = 0;
	for (const auto [i, x] : v | std::views::enumerate) { indexSum += i; x += int(i); }
	CHECK(indexSum == 3 && v == (std::vector<int>{ 10, 21, 32 }));
	for (const auto& [i, x] : std::views::enumerate(std::vector<int>{ 4 })) CHECK(i == 0 && x == 4);

	CHECK(_pdep_u64(0b1011, 0x0101010101010101) == 0x0000000001000101);
	CHECK(_pdep_u32(0xF, 0x80000001) == 0x80000001);
	CHECK(_pext_u32(0b10110010, 0b11110000) == 0b1011);
	CHECK(_pext_u64(~0ull, 0x8000000000000001) == 3);
	for (std::uint64_t x = 0; x < 256; ++x) CHECK(_pext_u64(_pdep_u64(x, 0x0101010101010101), 0x0101010101010101) == x);

	const __m256i a = _mm256_setr_epi32(1, -2, 3, -4, 5, -6, 7, -8);
	CHECK(_mm256_movemask_epi8(_mm256_cmpgt_epi32(_mm256_setzero_si256(), a)) == int(0xF0F0F0F0));
	CHECK(_mm256_extract_epi32(_mm256_min_epi32(a, _mm256_set1_epi32(0)), 7) == -8);
	__m128i b = _mm_setzero_si128();
	reinterpret_cast<__v8hu&>(b)[3] = 0xBEEF;
	CHECK(_mm_extract_epi16(b, 3) == 0xBEEF);
	CHECK(_mm_extract_epi16(_mm_blendv_epi8(b, _mm_set1_epi16(1), _mm_setr_epi16(-1, 0, 0, 0, 0, 0, 0, 0)), 0) == 1);
	std::puts("AppleCompat: all checks passed");
}
