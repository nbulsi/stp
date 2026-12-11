// Copyright (c) 2023-2026 The STP Authors
// SPDX-License-Identifier: MIT
#pragma once
#include "../stores/aig.hpp"
#include <stp/dep/aig_run.hpp>
#include <stp/dep/dep.hpp>
#include <utility>

namespace alice {
class dep_command : public command {
public:
  explicit dep_command(const environment::ptr &env) : command(env, "Compute dependency using fast STP column row indices") {
    add_option("--function,-f", truth_table, "hexadecimal target truth table (optional 0x prefix)", true);
    add_option("--divisors,-d", divisors, "semicolon-separated binary or 0x-prefixed hexadecimal truth tables", true);
    add_flag("--aig", use_aig, "run AIG resubstitution");
    add_flag("--experiment-one", experiment_one_requested, "compare one original Mockturtle pass and one paper STP pass");
    add_flag("--experiment-two", experiment_two_requested, "run original Mockturtle to convergence, then one paper STP pass");
    add_flag("--idsd", use_idsd, "use IDSD for paper dependency functions with more than four inputs");
    add_option("-o,--output", filename, "AIGER output for --aig (default: dep_result.aig)");
  }
protected:
  void execute() override {
    // Move state out immediately so successive interactive calls start cleanly.
    const auto target_text = std::exchange(truth_table, {});
    const auto divisor_text = std::exchange(divisors, {});
    const auto path = std::exchange(filename, {});
    const bool rewrite_aig = std::exchange(use_aig, false);
    const bool idsd = std::exchange(use_idsd, false);
    const bool experiment_one = std::exchange(experiment_one_requested, false);
    const bool experiment_two = std::exchange(experiment_two_requested, false);
    try {
      if (rewrite_aig && experiment_one == experiment_two)
        throw std::runtime_error("--aig requires exactly one of --experiment-one or --experiment-two");
      if (!rewrite_aig && (experiment_one || experiment_two || idsd))
        throw std::runtime_error("AIG experiment options and --idsd require --aig");
      if (rewrite_aig) {
        if (!target_text.empty() || !divisor_text.empty())
          throw std::runtime_error("--aig reads its truth tables from the current AIG");
        const auto output = path.empty() ? "dep_result.aig" : path;
        auto &entry = current_aig(env);
        using stp::aig::PaperExperiment;
        const auto experiment = experiment_two ? PaperExperiment::experiment_two
                                               : PaperExperiment::experiment_one;
        auto result = stp::aig::run_paper_resub(entry.network, experiment, idsd, env->out());
        write_aig_file(env, result, output);
        entry.network = std::move(result);
        return;
      }
      if (!path.empty()) throw std::runtime_error("--output requires --aig");
      const auto f = target_text.rfind("0x", 0) == 0 || target_text.rfind("0X", 0) == 0
                         ? target_text
                         : "0x" + target_text;
      const auto h = stp::dependency(f, split(divisor_text, ';'));
      env->out() << "[i] dependency truth table (11...1 -> 00...0): " << h << '\n';
    } catch (const std::exception &e) { env->out() << "[e] " << e.what() << '\n'; }
  }
private:
  static std::vector<std::string> split(const std::string &text, char separator) {
    std::vector<std::string> parts;
    size_t start = 0;
    do {
      const auto end = text.find(separator, start);
      auto part = text.substr(start, end == std::string::npos ? end : end - start);
      const auto first = part.find_first_not_of(" \t\r\n");
      if (first == std::string::npos) throw std::invalid_argument("empty input or divisor");
      part = part.substr(first, part.find_last_not_of(" \t\r\n") - first + 1);
      parts.push_back(part);
      if (end == std::string::npos) break;
      start = end + 1;
    } while (true);
    return parts;
  }
  std::string truth_table, divisors, filename;
  bool use_aig = false, use_idsd = false;
  bool experiment_one_requested = false, experiment_two_requested = false;
};
ALICE_ADD_COMMAND(dep, "Decomposition");
} // namespace alice

