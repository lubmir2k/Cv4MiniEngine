// Force-included into every C++ file on Apple builds (see CMakeLists.txt).
// Adds library features that Apple libc++ lacks. Each one switches itself off once libc++ has it.
#pragma once

#include <ranges>
#include <version>

#if !defined(__cpp_lib_ranges_enumerate)
namespace std::ranges::views
{
	struct __cv4_enumerate_fn : range_adaptor_closure<__cv4_enumerate_fn>
	{
		template<viewable_range R>
		constexpr auto operator()(R&& r) const
		{
			// zip stops at the shorter range, and the index is signed, as in std::views::enumerate.
			return zip(iota(range_difference_t<R>(0)), std::forward<R>(r));
		}
	};
	inline constexpr __cv4_enumerate_fn enumerate{};
}
#endif
