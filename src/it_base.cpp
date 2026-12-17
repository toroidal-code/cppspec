/**
 * @file
 * @brief ItBase's non-template members, compiled once
 */
#include "it_base.hpp"

#include <numeric>
#include "result.hpp"

namespace CppSpec {

Result ItBase::get_result() const {
  auto default_result = Result::success(this->get_location());
  if (results.empty()) {
    return default_result;
  }

  return std::accumulate(results.begin(), results.end(), default_result, &Result::reduce);
}

}  // namespace CppSpec
