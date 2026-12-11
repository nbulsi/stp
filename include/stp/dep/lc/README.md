# Paper resubstitution extensions

This directory contains the paper-specific Mockturtle and Kitty headers from the
author's working checkout at `9734159f622ea8c01e202e1e78df31a662c56ac6`,
and the author's modified ALSO decomposition headers from the ALSO working
checkout at `78d96df8191f2bb4114c1db7fefbbd8a8fc367c2`.

The paper build uses the existing Mockturtle and Kitty in `lib/mockturtle`
and the upstream ALSO sources in `lib/also` for shared functionality. The
paper target adds this directory to its include path for the extended
algorithms. The paper resubstitution functor uses STP's dependency solver.
