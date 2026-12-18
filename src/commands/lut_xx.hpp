#pragma once
#include "../stores/session.hpp"
#include <stp/lutxx/decompose.hpp>
#include <utility>

namespace alice
{
class lutxx_command : public command
{
public:
  explicit lutxx_command(const environment::ptr &env)
      : command(env, "44-LUT / 66-LUT pair decomposition (disjoint first)")
  {
    add_option("truth_table,-f,--function", truth_table,
               "hexadecimal truth table, or binary with 0b prefix and optional x", true);
    add_option("-x", lut_k,
               "target LUT size for pair decomposition (default: 4; supported: 4 or 6)", true);
    add_option("--filename,-o", filename, "output BENCH filename", true);
    add_option("--output", output, "output name", true);
    add_flag("--complete", complete, "fill remaining LUT don't-cares with 0 for simulation");
  }

protected:
  void execute() override
  {
    auto text = std::exchange(truth_table, {});
    const int k = std::exchange(lut_k, 4);
    const auto bench_filename = std::exchange(filename, "result.bench");
    const auto output_name = std::exchange(output, "po");
    const bool complete_tables = std::exchange(complete, false);
    try
    {
      if (text.empty())
        text = "0b" + current_truth_bits(env);
      const auto bits = stp::lutxx::parse_table(text);
      auto result = stp::lutxx::decompose(bits, k);
      if (!result.found)
      {
        env->out() << "[e] no " << k << k << "-LUT decomposition found\n";
        return;
      }
      if (complete_tables)
      {
        std::replace(result.my.begin(), result.my.end(), 'x', '0');
        std::replace(result.mx.begin(), result.mx.end(), 'x', '0');
      }
      env->out() << "[i] " << result.method << " (K=" << k << ")\n";
      if (!result.my.empty())
        print("MY", result.my, result.my_vars);
      print("MX", result.mx, result.mx_vars);
      unsigned variable_count = 0;
      while ((size_t{1} << variable_count) < bits.size())
        ++variable_count;
      stp::lutxx::write_bench(result, variable_count, bench_filename, output_name);
      if (!result.has_dont_cares())
        save_bench_result(env, bench_filename);
      env->out() << "[i] LUT result written to " << bench_filename << '\n';
      if (result.has_dont_cares())
        env->out() << "[i] Partial BENCH retains x; use --complete to export a simulatable BENCH\n";
    }
    catch (const std::exception &e)
    {
      env->out() << "[e] " << e.what() << '\n';
    }
  }

private:
  void print(const std::string &name, const std::string &tt, const std::vector<int> &vars)
  {
    env->out() << "[i] " << name << " = " << stp::lutxx::format_table(tt) << "  inputs (MSB->LSB):";
    for (int v : vars)
      env->out() << ' ' << (v == 0 ? "MY" : "x" + std::to_string(v));
    env->out() << '\n';
  }
  std::string truth_table;
  int lut_k = 4;
  bool complete = false;
  std::string filename = "result.bench";
  std::string output = "po";
};
ALICE_ADD_COMMAND(lutxx, "Decomposition");
} // namespace alice
