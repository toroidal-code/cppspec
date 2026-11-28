#include <format>
#include <iterator>
#include <source_location>
#include <string>

#include "cppspec.hpp"

using namespace CppSpec;

namespace {
int ran = 0;
int hooks = 0;
int let_calls = 0;

void reset_counters() {
  ran = 0;
  hooks = 0;
  let_calls = 0;
}

const Runnable& nth_child(const Runnable& parent, std::size_t n) {
  return **std::next(parent.get_children().begin(), static_cast<std::ptrdiff_t>(n));
}

const ItBase& nth_it(const Runnable& parent, std::size_t n) {
  return dynamic_cast<const ItBase&>(nth_child(parent, n));
}

bool has_status(const ItBase& example, Result::Status status) {
  return example.get_result().status() == status;
}
}  // namespace

// clang-format off
describe pending_spec("pending and skipped specs", $ {
  context("in describe", _ {
    it("does not run an xit block, and reports it skipped by xit", _ {
      reset_counters();
      Description inner("inner", $ { xit("a", _ { ++ran; }); });
      inner.timed_run();
      expect(ran).to_equal(0);
      expect(has_status(nth_it(inner, 0), Result::Status::Skipped)).to_be_true();
      expect(nth_it(inner, 0).get_result().get_message()).to_equal(std::string("Temporarily skipped with xit"));
    });

    it("does not run before_each or after_each around an xit", _ {
      reset_counters();
      Description inner("inner", $ {
        before_each([] { ++hooks; });
        after_each([] { ++hooks; });
        xit("a", _ { ++ran; });
      });
      inner.timed_run();
      expect(hooks).to_equal(0);
    });

    it("names an undescribed xit by its location", _ {
      Description inner("inner", $ { xit(_ { expect(1).to_equal(1); }); });
      inner.timed_run();
      auto loc = nth_it(inner, 0).get_location();
      expect(nth_it(inner, 0).get_description())
          .to_equal(std::format("example at {}:{}", loc.file_name(), loc.line()));
    });

    it("reports a block-less it as not yet implemented", _ {
      Description inner("inner", $ { it("todo"); });
      inner.timed_run();
      expect(has_status(nth_it(inner, 0), Result::Status::Pending)).to_be_true();
      expect(nth_it(inner, 0).get_result().get_message()).to_equal(std::string("Not yet implemented"));
      expect(nth_it(inner, 0).get_description()).to_equal(std::string("todo"));
    });

    it("runs a pending it's body and reports its failure as pending", _ {
      reset_counters();
      Description inner("inner", $ {
        it("rounds", _ {
          pending("bug 12");
          ++ran;
          expect(1).to_equal(2);
        });
      });
      inner.timed_run();
      expect(ran).to_equal(1);
      expect(has_status(nth_it(inner, 0), Result::Status::Pending)).to_be_true();
      expect(nth_it(inner, 0).get_result().get_message()).to_equal(std::string("bug 12"));
    });

    it("fails a pending it whose body passes", _ {
      Description inner("inner", $ {
        it("rounds", _ {
          pending("bug 12");
          expect(1).to_equal(1);
        });
      });
      inner.timed_run();
      expect(has_status(nth_it(inner, 0), Result::Status::Failure)).to_be_true();
    });

    it("lists every it inside an xcontext as skipped by xcontext, without running them", _ {
      reset_counters();
      Description inner("inner", $ {
        xcontext("parked", _ {
          it("a", _ { ++ran; });
          it(_ { ++ran; });
        });
      });
      inner.timed_run();
      const Runnable& parked = nth_child(inner, 0);
      expect(ran).to_equal(0);
      expect(parked.get_children().size()).to_equal(2UL);
      for (std::size_t i = 0; i < 2; ++i) {
        expect(has_status(nth_it(parked, i), Result::Status::Skipped)).to_be_true();
        expect(nth_it(parked, i).get_result().get_message())
            .to_equal(std::string("Temporarily skipped with xcontext"));
      }
    });

    it("lists the its of a context nested in an xcontext as skipped", _ {
      reset_counters();
      Description inner("inner", $ {
        xcontext("parked", _ {
          context("nested", _ { it("a", _ { ++ran; }); });
        });
      });
      inner.timed_run();
      const Runnable& nested = nth_child(nth_child(inner, 0), 0);
      expect(ran).to_equal(0);
      expect(has_status(nth_it(nested, 0), Result::Status::Skipped)).to_be_true();
    });

    it("runs no hooks inside an xcontext, including a parent's before_each", _ {
      reset_counters();
      Description inner("inner", $ {
        before_each([] { ++hooks; });
        xcontext("parked", _ {
          before_all([] { ++hooks; });
          before_each([] { ++hooks; });
          after_each([] { ++hooks; });
          after_all([] { ++hooks; });
          it("a", _ {});
        });
      });
      inner.timed_run();
      expect(hooks).to_equal(0);
    });

    it("never evaluates a let declared in an xcontext", _ {
      reset_counters();
      Description inner("inner", $ {
        xcontext("parked", _ {
          let(val, [] { return ++let_calls; });
          it("reads it", _ { expect(*val).to_equal(1); });
        });
      });
      inner.timed_run();
      expect(let_calls).to_equal(0);
    });

    it("runs a sibling context after an xcontext normally", _ {
      reset_counters();
      Description inner("inner", $ {
        xcontext("parked", _ { it("a", _ { ++ran; }); });
        context("normal", _ { it("b", _ { ++ran; expect(1).to_equal(1); }); });
      });
      inner.timed_run();
      expect(ran).to_equal(1);
      expect(has_status(nth_it(nth_child(inner, 1), 0), Result::Status::Success)).to_be_true();
    });

    it("exits successfully when the only non-passing specs are pending or skipped", _ {
      Description inner("inner", $ {
        xit("a", _ {});
        it("todo");
        it("known bug", _ {
          pending("bug");
          expect(1).to_equal(2);
        });
      });
      Runner runner;
      expect(runner.add_spec(inner).run().is_success()).to_be_true();
    });

    it("exits with failure when a pending it passes", _ {
      Description inner("inner", $ {
        it("fixed bug", _ {
          pending("bug");
          expect(1).to_equal(1);
        });
      });
      Runner runner;
      expect(runner.add_spec(inner).run().is_failure()).to_be_true();
    });
  });

  context("in describe_a", _ {
    it("does not run xit and names an undescribed one by location", _ {
      reset_counters();
      describe_a<std::string> inner("inner", std::string("abc"), $ {
        xit(_ { ++ran; is_expected().to_equal(std::string("abc")); });
        xit("described", _ { ++ran; });
      });
      inner.timed_run();
      auto loc = nth_it(inner, 0).get_location();
      expect(ran).to_equal(0);
      expect(nth_it(inner, 0).get_description())
          .to_equal(std::format("example at {}:{}", loc.file_name(), loc.line()));
      expect(has_status(nth_it(inner, 0), Result::Status::Skipped)).to_be_true();
      expect(has_status(nth_it(inner, 1), Result::Status::Skipped)).to_be_true();
    });

    it("lists its(_ { is_expected... }) inside an xcontext as skipped", _ {
      reset_counters();
      describe_a<std::string> inner("inner", std::string("abc"), $ {
        xcontext("parked", _ {
          it(_ { ++ran; is_expected().to_equal(std::string("abc")); });
        });
        xcontext("with a subject", std::string("xyz"), _ {
          it(_ { ++ran; is_expected().to_equal(std::string("xyz")); });
        });
      });
      inner.timed_run();
      expect(ran).to_equal(0);
      for (std::size_t i = 0; i < 2; ++i) {
        const ItBase& example = nth_it(nth_child(inner, i), 0);
        expect(has_status(example, Result::Status::Skipped)).to_be_true();
        expect(example.get_result().get_message()).to_equal(std::string("Temporarily skipped with xcontext"));
      }
    });

    it("lists the its of a subject xcontext under describe as skipped", _ {
      reset_counters();
      Description inner("inner", $ {
        xcontext(std::string("xyz"), _ { it(_ { ++ran; }); });
      });
      inner.timed_run();
      expect(ran).to_equal(0);
      expect(has_status(nth_it(nth_child(inner, 0), 0), Result::Status::Skipped)).to_be_true();
    });

    it("block-less it in describe_a is not yet implemented", _ {
      describe_a<std::string> inner("inner", std::string("abc"), $ { it("todo"); });
      inner.timed_run();
      expect(has_status(nth_it(inner, 0), Result::Status::Pending)).to_be_true();
    });
  });

  context("xdescribe", _ {
    it("lists every it in an xdescribe as skipped by xdescribe, and runs no before_all", _ {
      reset_counters();
      xdescribe inner("inner", $ {
        before_all([] { ++hooks; });
        it("a", _ { ++ran; });
        context("nested", _ { it("b", _ { ++ran; }); });
      });
      inner.timed_run();
      expect(ran).to_equal(0);
      expect(hooks).to_equal(0);
      for (const ItBase* example : {&nth_it(inner, 0), &nth_it(nth_child(inner, 1), 0)}) {
        expect(has_status(*example, Result::Status::Skipped)).to_be_true();
        expect(example->get_result().get_message()).to_equal(std::string("Temporarily skipped with xdescribe"));
      }
    });

    it("lists every it in an xdescribe_a as skipped", _ {
      reset_counters();
      xdescribe_a<std::string> inner("inner", std::string("abc"), $ {
        it(_ { ++ran; is_expected().to_equal(std::string("abc")); });
        it("described", _ { ++ran; });
      });
      inner.timed_run();
      expect(ran).to_equal(0);
      expect(has_status(nth_it(inner, 0), Result::Status::Skipped)).to_be_true();
      expect(has_status(nth_it(inner, 1), Result::Status::Skipped)).to_be_true();
    });
  });

  context("counting", _ {
    it("counts pending and skipped leaves", _ {
      Description inner("inner", $ {
        xit("a", _ {});
        it("todo");
        it("known bug", _ {
          pending("bug");
          expect(1).to_equal(2);
        });
        it("passes", _ { expect(1).to_equal(1); });
        xcontext("parked", _ {
          it("b", _ {});
          it("c", _ {});
        });
      });
      inner.timed_run();
      expect(inner.num_pending()).to_equal(2UL);
      expect(inner.num_skipped()).to_equal(3UL);
      expect(inner.num_failures()).to_equal(0UL);
      expect(inner.num_tests()).to_equal(6UL);
    });
  });
});

CPPSPEC_MAIN(pending_spec);
