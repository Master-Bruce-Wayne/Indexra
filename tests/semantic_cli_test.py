"""Opt-in integration test: python tests/semantic_cli_test.py path/to/indexra."""
import os
import subprocess
import sys

exe = os.path.abspath(sys.argv[1])
run = subprocess.run([exe], input="/compare machine learning\n/mode hybrid\ntree\n/auto Alg\n/exit\n", text=True, capture_output=True, timeout=120)
assert run.returncode == 0, run.stderr
assert "Semantic search unavailable" not in run.stderr, run.stderr
assert "[semantic: 5 results" in run.stdout
semantic = run.stdout.split("[semantic:", 1)[1].split("[hybrid:", 1)[0]
assert "machine learning models" in semantic
hybrid_tree = run.stdout.split("Mode: hybrid", 1)[1]
assert "Segment trees" in hybrid_tree and "binary search trees" in hybrid_tree
assert "algorithmic" in hybrid_tree
