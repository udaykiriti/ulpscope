// Machine-readable sweep reports, and the regression check that compares two
// of them. Used by ulpscope-check to gate CI.
#pragma once

#include <string>
#include <vector>

#include "core/sweep.h"

namespace ulpscope {

std::string reportToJson(const std::vector<FunctionSummary> &rows,
                         const std::string &library, uint64_t toleranceUlp);

// Reads a report written by reportToJson. Returns false and sets *error if the
// text is not one.
bool reportFromJson(const std::string &text, std::vector<FunctionSummary> *rows,
                    std::string *error);

struct Regression {
  std::string symbol;
  std::string reason;
};

// What got worse from `base` to `current`: a higher mismatch rate, a larger
// maximum error, a function that ran before and now fails or is missing, or a
// new function that is not clean. Rates rather than counts, so a report with a
// different sample size still compares fairly.
std::vector<Regression> findRegressions(const std::vector<FunctionSummary> &base,
                                        const std::vector<FunctionSummary> &current);

} // namespace ulpscope
