#pragma once

#include "runner.hpp"

namespace CppSpec {

/**
 * @brief Build a Runner from the command line: the formatter --format (or --verbose) names, plus a JUnit XML file
 *        when --output-junit names one
 *
 * An unknown option or format prints the usage and exits.
 *
 * @param argc the argument count, as main receives it
 * @param argv the arguments, as main receives them
 * @return the Runner
 */
Runner parse(int argc, char** argv);

}  // namespace CppSpec
