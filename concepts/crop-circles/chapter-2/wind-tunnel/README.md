# The wind tunnel

`setup.cpp` is an **altered** version of `src/setup.cpp` from [FluidX3D](https://github.com/ProjectPhysX/FluidX3D) by Dr. Moritz Lehmann. It stays under FluidX3D's own licence: free for non-commercial use, see [LICENSE.md](https://github.com/ProjectPhysX/FluidX3D/blob/master/LICENSE.md).

The only other change is in `src/defines.hpp`: `BENCHMARK` off; `FP16S`, `FORCE_FIELD`, `EQUILIBRIUM_BOUNDARIES`, `MOVING_BOUNDARIES` and `SUBGRID` on.

Settings: Reynolds number 20,000, 32 cells (56 for a few) across each solid, box 4 x 6 x 4 diameters, forces averaged over the last 60% of the run. Results are in the page as tables of drag, lift and turning force against angle.

Known tests: a flat disc (6% thick) gave a lift coefficient of 0.36 at 15 degrees on the coarse grid and 0.44 on the fine one (0.62 and 0.77 at 25 degrees). A ball gave a drag coefficient of 0.60. Spinning runs were not checked against known values and were not used.

Watch out: gaps narrower than a cell can seal in a little fluid, which bounces to and fro every step and reads as a large false force. We fill those cells and average over an odd number of steps.
