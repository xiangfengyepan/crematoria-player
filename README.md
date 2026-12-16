# Routefinder: a player for Crematoria

AI player in C++ for Crematoria, a strategy game on a 40 × 80 grid in which
four players compete over 120 rounds. It was written for the programming
competition of EDA, a subject at UPC – FIB, in autumn 2023.

- Breadth-first search finds the nearest gems, elevators, caves and enemies.
- A priority queue decides which unit moves first in each round.
- Pioneers plan each trip to the surface so that they are back before the sun
  reaches them.

Only the player is here. The game itself belongs to the course, so this file
does not compile on its own.

## Licence

University coursework, all rights reserved: you can read it, but not copy or
reuse it. See [LICENSE](LICENSE).
