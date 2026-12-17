/**
 * @file
 * @brief Pretty's non-template members and explicit specializations, compiled once
 */
#include <algorithm>
#include <cctype>
#include <format>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "matchers/pretty_matchers.hpp"

namespace CppSpec {

std::string Pretty::address_of(const void* address) {
  return std::format("{}", address);
}

template <>
std::string Pretty::to_word<bool>(const bool& item) {
  return item ? "true" : "false";
}

template <>
std::string Pretty::to_word<unsigned char>(const unsigned char& item) {
  return std::to_string(item);
}

template <>
std::string Pretty::to_word<signed char>(const signed char& item) {
  return std::to_string(item);
}

template <>
std::string Pretty::to_word<std::true_type>(const std::true_type& /* item */) {
  return "true";
}

template <>
std::string Pretty::to_word<std::false_type>(const std::false_type& /* item */) {
  return "false";
}

template <>
std::string Pretty::inspect_object<std::string>(const std::string& o) {
  return std::format("(std::string) => \"{}\"", o);
}

template <>
std::string Pretty::inspect_object<std::string_view>(const std::string_view& o) {
  return std::format("(std::string_view) => \"{}\"", o);
}

std::string Pretty::name_to_sentence(const std::string& n) const {
  return split_words(name(n));
}

std::string Pretty::name(const std::string& name) const {
  if (_name.empty()) {
    return last(name, ':');
  }
  return _name;
}

std::string Pretty::split_words(const std::string& sym) {
  return std::regex_replace(sym, std::regex("_"), " ");
}

std::string Pretty::underscore(const std::string& word) {
  std::string str = std::regex_replace(word, std::regex("([A-Z]+)([A-Z][a-z])"), "$1_$2");
  str = std::regex_replace(str, std::regex("([a-z\\d])([A-Z])"), "$1_$2");
  str = std::regex_replace(str, std::regex("-"), "_");
  // A lambda, not ::tolower: where std.compat is imported ::tolower also names <locale>'s template, and an overload set
  // with a template cannot be passed to a deduced parameter. The cast keeps a negative char in tolower's domain.
  std::ranges::transform(str, str.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return str;
}

// The last non-empty piece of s between delimiters, or an empty string when s has none.
std::string Pretty::last(const std::string& s, const char delim) {
  std::vector<std::string> elems;
  std::stringstream ss(s);
  std::string item;
  while (getline(ss, item, delim)) {
    if (!item.empty()) {
      elems.push_back(item);
    }
  }
  return elems.empty() ? std::string() : elems.back();
}

std::string Pretty::improve_hash_formatting(const std::string& inspect_string) {
  return std::regex_replace(inspect_string, std::regex("(\\S)=>(\\S)"), "$1 => $2");
}

}  // namespace CppSpec
