// SPDX-License-Identifier: MIT
#pragma once

#include "../stores/aig.hpp"
#include <utility>

namespace alice
{
class aig_command : public command
{
public:
  explicit aig_command(const environment::ptr &env)
      : command(env, "Read, write, or report statistics for an AIG")
  {
    add_option("action", action, "read_aiger or write_aiger; omit for statistics");
    add_option("filename", filename, "AIGER filename");
  }

protected:
  void execute() override
  {
    const auto operation = std::exchange(action, {});
    const auto path = std::exchange(filename, {});
    try
    {
      if (operation.empty())
        env->out() << "[i] AIG " << stp::aig_summary(current_aig(env).network) << '\n';
      else if (path.empty())
        throw std::runtime_error("provide an AIGER filename");
      else if (operation == "read_aiger")
        read_aig_file(env, path);
      else if (operation == "write_aiger")
        write_aig_file(env, current_aig(env).network, path);
      else
        throw std::runtime_error("use aig read_aiger <file> or aig write_aiger <file>");
    }
    catch (const std::exception &error) { env->out() << "[e] " << error.what() << '\n'; }
  }

private:
  std::string action, filename;
};
ALICE_ADD_COMMAND(aig, "AIG");

template<bool Read>
class aiger_file_command : public command
{
public:
  explicit aiger_file_command(const environment::ptr &env)
      : command(env, Read ? "Read a combinational AIGER circuit" : "Write the current AIGER circuit")
  {
    add_option("filename", filename, "AIGER filename")->required();
  }

protected:
  void execute() override
  {
    const auto path = std::exchange(filename, {});
    try
    {
      if constexpr (Read) read_aig_file(env, path);
      else write_aig_file(env, current_aig(env).network, path);
    }
    catch (const std::exception &error) { env->out() << "[e] " << error.what() << '\n'; }
  }

private:
  std::string filename;
};
using read_aiger_command = aiger_file_command<true>;
using write_aiger_command = aiger_file_command<false>;
ALICE_ADD_COMMAND(read_aiger, "AIG");
ALICE_ADD_COMMAND(write_aiger, "AIG");
} // namespace alice
