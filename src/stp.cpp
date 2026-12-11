// Copyright (c) 2023-2026 The STP Authors
// SPDX-License-Identifier: MIT

#include "stores/session.hpp"
#include "commands/aig.hpp"
#include "commands/approximate_dsd.hpp"
#include "commands/dep.hpp"
#include "commands/dsd.hpp"
#include "commands/lut_xx.hpp"
#include "commands/read.hpp"
#include "commands/show.hpp"
#include "commands/sim.hpp"
#include "commands/sopcec.hpp"

#if defined(ALICE_PYTHON) || defined(ALICE_CINTERFACE)
ALICE_MAIN(stp)
#else
int main(int argc, char **argv)
{
  _ALICE_MAIN_BODY(stp)

  if (argc == 1)
  {
    std::cout << "Ningbo University, STP - A Semi-Tensor Product Engine\n"
                 "Type 'help' for commands, 'quit' to exit.\n";
  }

  return cli.run(argc, argv);
}
#endif
