// Stands in for the x86 header on Apple Silicon. Only on the include path for Apple arm64 builds.
//
// SSE to AVX2 (what this project targets by default) comes from SIMDe, which implements the
// intrinsics with NEON or plain C. SIMDe results are meant to be bit-identical for the integer ones.
#pragma once

#if !defined(__aarch64__)
#error "AppleCompat/include/immintrin.h is only for arm64."
#endif

#define SIMDE_ENABLE_NATIVE_ALIASES 1
#include <simde/x86/avx2.h>
#include <simde/x86/fma.h>
#include <simde/x86/avx512.h>

#include <cstdint>

// SIMDe only declares the mask types with its own prefix.
using __mmask8 = simde__mmask8;
using __mmask16 = simde__mmask16;
using __mmask32 = simde__mmask32;
using __mmask64 = simde__mmask64;

// Element-typed vectors, used by the project to access single elements.
#define CV4_VECTOR_TYPES(suffix, T, n128, n256, n512) \
	typedef T __v##n128##suffix __attribute__((__vector_size__(16), __may_alias__)); \
	typedef T __v##n256##suffix __attribute__((__vector_size__(32), __may_alias__)); \
	typedef T __v##n512##suffix __attribute__((__vector_size__(64), __may_alias__));
CV4_VECTOR_TYPES(qi, signed char, 16, 32, 64)
CV4_VECTOR_TYPES(qu, unsigned char, 16, 32, 64)
CV4_VECTOR_TYPES(hi, short, 8, 16, 32)
CV4_VECTOR_TYPES(hu, unsigned short, 8, 16, 32)
CV4_VECTOR_TYPES(si, int, 4, 8, 16)
CV4_VECTOR_TYPES(su, unsigned int, 4, 8, 16)
CV4_VECTOR_TYPES(di, long long, 2, 4, 8)
CV4_VECTOR_TYPES(du, unsigned long long, 2, 4, 8)
#undef CV4_VECTOR_TYPES

// SIMDe's aliases are macros with fixed parameters, which can't take an argument containing
// a comma outside parentheses, like a template argument list.
#undef _mm_blendv_epi8
#define _mm_blendv_epi8(...) simde_mm_blendv_epi8(__VA_ARGS__)

// BMI2, which SIMDe doesn't have.
inline std::uint64_t _pdep_u64(std::uint64_t src, std::uint64_t mask) noexcept
{
	std::uint64_t result = 0;
	for (; mask; mask &= mask - 1, src >>= 1)
		if (src & 1)
			result |= mask & (~mask + 1);
	return result;
}
inline std::uint32_t _pdep_u32(std::uint32_t src, std::uint32_t mask) noexcept
{
	return static_cast<std::uint32_t>(_pdep_u64(src, mask));
}
inline std::uint64_t _pext_u64(std::uint64_t src, std::uint64_t mask) noexcept
{
	std::uint64_t result = 0;
	for (std::uint64_t bit = 1; mask; mask &= mask - 1, bit <<= 1)
		if (src & mask & (~mask + 1))
			result |= bit;
	return result;
}
inline std::uint32_t _pext_u32(std::uint32_t src, std::uint32_t mask) noexcept
{
	return static_cast<std::uint32_t>(_pext_u64(src, mask));
}

// AVX-512 intrinsics that SIMDe 0.8.2 lacks. The code that names them is behind
// `if constexpr (kEnableAVX512)`, which is false here, but the names must still resolve.
// Declared and deliberately never defined: a real use is a link error, not a wrong result.
#define CV4_AVX512_STUB(Result, name) template<class... Args> Result name(Args...);
CV4_AVX512_STUB(__mmask8, _mm_cmpeq_epi16_mask)
CV4_AVX512_STUB(__mmask8, _mm_cmpeq_epi32_mask)
CV4_AVX512_STUB(__mmask16, _mm_cmpeq_epi8_mask)
CV4_AVX512_STUB(__mmask8, _mm_cmpgt_epi16_mask)
CV4_AVX512_STUB(__mmask8, _mm_cmpgt_epi32_mask)
CV4_AVX512_STUB(__mmask16, _mm_cmpgt_epi8_mask)
CV4_AVX512_STUB(__mmask8, _mm_cmpgt_epu16_mask)
CV4_AVX512_STUB(__mmask8, _mm_cmpgt_epu32_mask)
CV4_AVX512_STUB(__mmask16, _mm_cmpgt_epu8_mask)
CV4_AVX512_STUB(void, _mm_mask_compressstoreu_epi16)
CV4_AVX512_STUB(void, _mm_mask_compressstoreu_epi32)
CV4_AVX512_STUB(void, _mm_mask_compressstoreu_epi8)
CV4_AVX512_STUB(void, _mm_mask_i32scatter_epi32)
CV4_AVX512_STUB(__m128i, _mm_mask_srai_epi16)
CV4_AVX512_STUB(__m128i, _mm_mask_srai_epi32)
CV4_AVX512_STUB(__m128i, _mm_mask_srli_epi16)
CV4_AVX512_STUB(__m128i, _mm_mask_srli_epi32)
CV4_AVX512_STUB(__m128i, _mm_mask_sub_epi16)
CV4_AVX512_STUB(__m128i, _mm_mask_sub_epi32)
CV4_AVX512_STUB(__m128i, _mm_mask_sub_epi8)
CV4_AVX512_STUB(__m128i, _mm_maskz_compress_epi16)
CV4_AVX512_STUB(__m128i, _mm_maskz_compress_epi32)
CV4_AVX512_STUB(__m128i, _mm_maskz_compress_epi8)
CV4_AVX512_STUB(__m128i, _mm_mmask_i32gather_epi32)
CV4_AVX512_STUB(int, _mm_reduce_min_epi8)
CV4_AVX512_STUB(int, _mm_reduce_min_epu8)
CV4_AVX512_STUB(__m128i, _mm_sllv_epi16)
CV4_AVX512_STUB(__m128i, _mm_srav_epi16)
CV4_AVX512_STUB(__mmask8, _mm_test_epi16_mask)
CV4_AVX512_STUB(__mmask8, _mm_test_epi32_mask)
CV4_AVX512_STUB(__mmask16, _mm_test_epi8_mask)
CV4_AVX512_STUB(__m256i, _mm256_alignr_epi32)
CV4_AVX512_STUB(__m256i, _mm256_and_epi32)
CV4_AVX512_STUB(__mmask16, _mm256_cmpeq_epi16_mask)
CV4_AVX512_STUB(__mmask8, _mm256_cmpeq_epi32_mask)
CV4_AVX512_STUB(__mmask32, _mm256_cmpeq_epi8_mask)
CV4_AVX512_STUB(__mmask16, _mm256_cmpgt_epi16_mask)
CV4_AVX512_STUB(__mmask8, _mm256_cmpgt_epi32_mask)
CV4_AVX512_STUB(__mmask32, _mm256_cmpgt_epi8_mask)
CV4_AVX512_STUB(__mmask16, _mm256_cmpgt_epu16_mask)
CV4_AVX512_STUB(__mmask8, _mm256_cmpgt_epu32_mask)
CV4_AVX512_STUB(__mmask32, _mm256_cmpgt_epu8_mask)
CV4_AVX512_STUB(__m128i, _mm256_cvtepi16_epi8)
CV4_AVX512_STUB(__m128i, _mm256_cvtepi32_epi16)
CV4_AVX512_STUB(__m128i, _mm256_cvtepi32_epi8)
CV4_AVX512_STUB(__m128i, _mm256_cvtepi64_epi16)
CV4_AVX512_STUB(__m128i, _mm256_cvtepi64_epi32)
CV4_AVX512_STUB(__m256d, _mm256_cvtepu32_pd)
CV4_AVX512_STUB(__m128i, _mm256_cvttpd_epu32)
CV4_AVX512_STUB(__m256i, _mm256_cvttps_epi64)
CV4_AVX512_STUB(__m256i, _mm256_cvttps_epu32)
CV4_AVX512_STUB(__m256i, _mm256_mask_add_epi8)
CV4_AVX512_STUB(void, _mm256_mask_compressstoreu_epi16)
CV4_AVX512_STUB(void, _mm256_mask_compressstoreu_epi8)
CV4_AVX512_STUB(void, _mm256_mask_i32scatter_epi32)
CV4_AVX512_STUB(__m256i, _mm256_mask_srai_epi16)
CV4_AVX512_STUB(__m256i, _mm256_mask_srai_epi32)
CV4_AVX512_STUB(__m256i, _mm256_mask_srli_epi16)
CV4_AVX512_STUB(__m256i, _mm256_mask_srli_epi32)
CV4_AVX512_STUB(__m256i, _mm256_mask_sub_epi16)
CV4_AVX512_STUB(__m256i, _mm256_mask_sub_epi32)
CV4_AVX512_STUB(__m256i, _mm256_mask_sub_epi8)
CV4_AVX512_STUB(__m256i, _mm256_maskz_compress_epi16)
CV4_AVX512_STUB(__m256i, _mm256_maskz_compress_epi8)
CV4_AVX512_STUB(__m256i, _mm256_mmask_i32gather_epi32)
CV4_AVX512_STUB(__m256i, _mm256_mullo_epi64)
CV4_AVX512_STUB(__m256i, _mm256_sllv_epi16)
CV4_AVX512_STUB(__m256i, _mm256_srav_epi16)
CV4_AVX512_STUB(__mmask16, _mm256_test_epi16_mask)
CV4_AVX512_STUB(__mmask32, _mm256_test_epi8_mask)
CV4_AVX512_STUB(__m512i, _mm512_alignr_epi32)
CV4_AVX512_STUB(__mmask32, _mm512_cmpeq_epi16_mask)
CV4_AVX512_STUB(__mmask32, _mm512_cmpgt_epu16_mask)
CV4_AVX512_STUB(__mmask16, _mm512_cmpgt_epu32_mask)
CV4_AVX512_STUB(__m256i, _mm512_cvt_roundpd_epi32)
CV4_AVX512_STUB(__m512i, _mm512_cvt_roundps_epi32)
CV4_AVX512_STUB(__m512i, _mm512_cvtepi16_epi64)
CV4_AVX512_STUB(__m256i, _mm512_cvtepi32_epi16)
CV4_AVX512_STUB(__m512i, _mm512_cvtepi32_epi64)
CV4_AVX512_STUB(__m128i, _mm512_cvtepi32_epi8)
CV4_AVX512_STUB(__m512d, _mm512_cvtepi32_pd)
CV4_AVX512_STUB(__m128i, _mm512_cvtepi64_epi16)
CV4_AVX512_STUB(__m512i, _mm512_cvtepi8_epi32)
CV4_AVX512_STUB(__m512i, _mm512_cvtepu16_epi64)
CV4_AVX512_STUB(__m512i, _mm512_cvtepu32_epi64)
CV4_AVX512_STUB(__m512d, _mm512_cvtepu32_pd)
CV4_AVX512_STUB(__m512i, _mm512_cvtepu8_epi16)
CV4_AVX512_STUB(__m512i, _mm512_cvtepu8_epi32)
CV4_AVX512_STUB(__m256i, _mm512_cvttpd_epi32)
CV4_AVX512_STUB(__m256i, _mm512_cvttpd_epu32)
CV4_AVX512_STUB(__m512i, _mm512_cvttps_epu32)
CV4_AVX512_STUB(__m512i, _mm512_i32gather_epi32)
CV4_AVX512_STUB(void, _mm512_mask_compressstoreu_epi8)
CV4_AVX512_STUB(__m512i, _mm512_mask_i32gather_epi32)
CV4_AVX512_STUB(void, _mm512_mask_i32scatter_epi32)
CV4_AVX512_STUB(__m512i, _mm512_mask_srai_epi16)
CV4_AVX512_STUB(__m512i, _mm512_mask_srai_epi32)
CV4_AVX512_STUB(__m512i, _mm512_mask_srli_epi16)
CV4_AVX512_STUB(__m512i, _mm512_mask_srli_epi32)
CV4_AVX512_STUB(__m512i, _mm512_mask_sub_epi16)
CV4_AVX512_STUB(__m512i, _mm512_maskz_compress_epi16)
CV4_AVX512_STUB(__m512i, _mm512_maskz_compress_epi8)
CV4_AVX512_STUB(__m512i, _mm512_maskz_sllv_epi64)
CV4_AVX512_STUB(__m512i, _mm512_mulhi_epu16)
CV4_AVX512_STUB(int, _mm512_reduce_add_epi32)
CV4_AVX512_STUB(long long, _mm512_reduce_add_epi64)
CV4_AVX512_STUB(__m512i, _mm512_srav_epi32)
CV4_AVX512_STUB(__m512i, _mm512_undefined_epi32)
#undef CV4_AVX512_STUB
