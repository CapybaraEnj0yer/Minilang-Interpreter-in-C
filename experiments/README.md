# Performance Experiments

- **Experiment A (Student 1):** Source program size scaling (`100`, `1,000`, `10,000` sequential assignments). Measure lexer, parser, and execution times, token counts, and AST node counts across 5+ trials per size.
- **Experiment B (Student 3):** Loop workload scaling (`1,000`, `10,000`, `100,000` iterations). Measure execution time and step counts across 5+ trials per workload.

Place generator/timing scripts in `experiments/scripts/` and raw CSV outputs in `experiments/data/`.
