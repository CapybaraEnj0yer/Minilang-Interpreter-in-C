# Performance Experiments

- **Experiment A (Student 1):** Source program size scaling (`100`, `1,000`, `10,000` sequential assignments).
  - Generator: `experiments/scripts/gen_exp_a.py`
  - Benchmark harness: `experiments/scripts/bench_exp_a.c`
  - Outputs: `experiments/data/exp_a_results.csv` (7 trials per size) and `experiments/exp_a_raw.csv` (mean phase timings)
- **Experiment B (Student 3):** Loop workload scaling (`1,000`, `10,000`, `100,000` iterations).
  - Runner: `experiments/run_exp_b.py`
  - Outputs: `experiments/exp_b_raw.csv` (5 runs per workload) and `experiments/exp_b_summary.txt`
- **Comparison Charts (Student 3):**
  - Plot script: `experiments/plot_charts.py`
  - Outputs: `experiments/exp_b_loop_scaling.png` and `experiments/exp_a_vs_b_comparison.png`
