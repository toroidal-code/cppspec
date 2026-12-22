#include "cppspec.hpp"

using namespace CppSpec;

// Very simple int<=>int custom matcher
struct CustomMatcher : public Matchers::MatcherBase<int, int> {
  CustomMatcher(Expectation<int>& expectation, int expected)
      : Matchers::MatcherBase<int, int>(expectation, expected) {};
  bool match() override { return expected() == actual(); }
};

// A matcher with no expected value.
struct IsEven : public Matchers::MatcherBase<int, int> {
  explicit IsEven(Expectation<int>& expectation) : Matchers::MatcherBase<int, int>(expectation, 0) {}
  std::string verb() override { return "be even"; }
  std::string description() override { return "be even"; }
  bool match() override { return actual() % 2 == 0; }
};

// A matcher template over the actual type, with two arguments.
template <typename A>
struct Between : public Matchers::MatcherBase<A, A> {
  A high;
  Between(Expectation<A>& expectation, A low, A high) : Matchers::MatcherBase<A, A>(expectation, low), high(high) {}
  std::string verb() override { return "be between"; }
  std::string description() override {
    return "be between " + std::to_string(this->expected()) + " and " + std::to_string(high);
  }
  bool match() override { return this->expected() <= this->actual() && this->actual() <= high; }
};

// The matchers by name, as a project writes them.
auto equal_int(int expected) {
  return matcher<CustomMatcher>(expected);
}
auto be_even() {
  return matcher<IsEven>();
}
template <typename T>
auto be_between(T low, T high) {
  return matcher<Between>(low, high);
}

// clang-format off
describe expectation_spec("Expectation", $ {
  context(".to", _ {
    it("accepts a custom MatcherBase subclass", _ {
      auto e = expect(2);
      e.to(CustomMatcher(e, 2));
    });
  });

  context(".to(matcher<M>(args...))", _ {
    it("builds a user's matcher against the expectation", _ {
      expect(2).to(equal_int(2));
      expect(4).to(be_even());
      expect(2).to(matcher<CustomMatcher>(2));
    });

    it("negates through not_()", _ {
      expect(3).not_().to(be_even());
      expect(2).not_().to(equal_int(3));
    });

    it("builds a matcher template for the actual type", _ {
      expect(5).to(be_between(1, 9));
      expect(2.5).to(be_between(2.0, 3.0));
      expect(10).not_().to(be_between(1, 9));
    });

    it("holds its arguments until the expectation runs the matcher", _ {
      auto deferred = be_between(1, 9);
      expect(4).to(std::move(deferred));
    });

    it("passes a custom message through", _ {
      expect(4).to(be_even(), "four is even");
    });
  });

  context(".to_be_true", _ {
    it("is true when true", _ {
      expect(true).to_be_true();
    });

    it("is false when false", _ {
      expect(false).not_().to_be_true();
    });
  });

  context(".to_be_false", _ {
    it("is true when false", _ {
      expect(false).to_be_false();
    });

    it("is false when true", _ {
      expect(true).not_().to_be_false();
    });
  });

  context(".to_fail", _ {
    it("is true when Result is false", _ {
      expect(Result::failure(std::source_location::current())).to_fail();
    });

    it("is false when Result is true", _ {
      //expect(expect(Result::success(std::source_location::current())).ignore().to_fail().get_status()).to_be_false();
      //expect(expect(Result::success(std::source_location::current())).ignore().to_fail()).to_fail();
    });
  });

  context(".to_fail_with", _ {
    it("is true when Result is false and messages match", _ {
      expect(Result::failure_with(std::source_location::current(), "failure")).to_fail_with("failure");
    });

    context("is false when Result", _ {
      it("is false and messages don't match", _ {
        //expect(
          //expect(Result::failure_with(std::source_location::current(), "fail")).ignore().to_fail_with("failure").get_status()
        //).to_be_false();
      });

      it("is true and messages match", _ {
        //expect(
            //expect(Result::success_with(std::source_location::current(), "failure")).ignore().to_fail_with("failure").get_status()
        //).to_be_false();
      });

      it("is true and messages don't match", _ {
        //expect(
            //expect(Result::success_with(std::source_location::current(), "fail")).ignore().to_fail_with("failure").get_status()
        //).to_be_false();
      });
    });
  });

  context(".ignore()", _ {
    ItD i(std::source_location::current(), _ {});
#undef expect
    // TODO: Allow lets take a &self that refers to calling it?
    let(e, [&] { return i.expect(5); });
#define expect self.expect

    it("flips the ignored flag", _ {
      expect(e->ignored()).to_be_false();
      expect(e->ignore().ignored()).to_be_true();
    });

    it("makes it so that matches do not alter the status of the parent", _ {
      expect([=]() mutable {
        e->ignore().to_equal(4);
        return i.get_result().is_success();
      }).to_be_true();
    });

    it("still returns Result::failure on match failure", _ {
      // expect([=]() mutable {
      //   return e->ignore().to_equal(4);
      // }).to_fail();
    });
  });

  context("ExpectationFunc", _ {
	it("is lazy", _{
	  // MSVCC optimizes this away into an int, when
	  // we explicitly want a function. Any other time
	  // that would be perfectly okay.
      std::function<int()> foo = [] { return 1 + 2; };
      ExpectationFunc<decltype(foo)> expectation(self, foo, std::source_location::current());
      expect(expectation.get_target()).to_equal(3);
    });
  });
});

CPPSPEC_MAIN(expectation_spec);
