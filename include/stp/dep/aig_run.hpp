// SPDX-License-Identifier: MIT
#pragma once
#include <ostream>
#include <stp/aig/aiger.hpp>

namespace stp::aig
{
enum class PaperExperiment { experiment_one, experiment_two };
Network run_paper_resub(const Network &network, PaperExperiment experiment, bool idsd, std::ostream &log);
}
