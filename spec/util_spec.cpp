#include <chrono>
#include <cstdint>
#include <format>
#include <limits>
#include <string>

#include "cppspec.hpp"

using namespace CppSpec;

// clang-format off
describe util_spec("Util", $ {
  context("format_value", _ {
    it("prints each arithmetic type as std::format(\"{}\") does", _ {
      expect(Util::format_value(true)).to_equal(std::format("{}", true));
      expect(Util::format_value('x')).to_equal(std::format("{}", 'x'));
      expect(Util::format_value(static_cast<signed char>(-7))).to_equal(std::format("{}", static_cast<signed char>(-7)));
      expect(Util::format_value(static_cast<std::uint8_t>(200))).to_equal(std::format("{}", static_cast<std::uint8_t>(200)));
      expect(Util::format_value(static_cast<short>(-3))).to_equal(std::format("{}", static_cast<short>(-3)));
      expect(Util::format_value(std::numeric_limits<long long>::min()))
          .to_equal(std::format("{}", std::numeric_limits<long long>::min()));
      expect(Util::format_value(std::numeric_limits<unsigned long long>::max()))
          .to_equal(std::format("{}", std::numeric_limits<unsigned long long>::max()));
    });

    it("prints a float as the float it is, not widened to double", _ {
      expect(Util::format_value(0.1F)).to_equal(std::format("{}", 0.1F));
      expect(Util::format_value(0.1F)).to_equal("0.1");
      expect(Util::format_value(1.0 / 3)).to_equal(std::format("{}", 1.0 / 3));
      expect(Util::format_value(2.5L)).to_equal(std::format("{}", 2.5L));
    });

// MSVC's standard library has no formatter for __int128, even where clang-cl provides the type.
#if defined(__SIZEOF_INT128__) && !defined(_MSVC_STL_VERSION)
    it("prints an integer wider than long long in full", _ {
      const __int128 wide = static_cast<__int128>(1) << 70;
      expect(Util::format_value(wide)).to_equal(std::format("{}", wide));
      expect(Util::format_value(-wide)).to_equal(std::format("{}", -wide));
      const unsigned __int128 uwide = static_cast<unsigned __int128>(1) << 100;
      expect(Util::format_value(uwide)).to_equal(std::format("{}", uwide));
    });
#endif

    it("copies text as it is", _ {
      expect(Util::format_value(std::string("a {} b"))).to_equal("a {} b");
      expect(Util::format_value("lit")).to_equal("lit");
    });

    it("prints any other formattable type through std::format", _ {
      expect(Util::format_value(std::chrono::milliseconds(5))).to_equal("5ms");
    });
  });

  context("concat", _ {
    it("joins its parts in order", _ {
      expect(Util::concat({"a", "", "bc"})).to_equal("abc");
    });
  });
});
// clang-format on

CPPSPEC_MAIN(util_spec);
