"""Opt-in integration test: python tests/semantic_cli_test.py path/to/indexra."""
import os
import subprocess
import sys

exe = os.path.abspath(sys.argv[1])
run = subprocess.run([exe], input="neural networks\nML\n/compare algorithmic\n/mode lexical\ntree\n/auto Alg\n/exit\n", text=True, capture_output=True, timeout=120)
assert run.returncode == 0, run.stderr
assert "Semantic search unavailable" not in run.stderr, run.stderr
assert "Search mode: hybrid" in run.stdout
sections = run.stdout.split("[hybrid:")
assert len(sections) >= 3, run.stdout
for section in sections[1:3]:
    first_result = next(line for line in section.splitlines() if "machine learning models" in line)
    assert first_result.split()[0:2] == ["1", "13"], first_result
assert "[semantic: 5 results" in run.stdout
lexical_tree = run.stdout.split("Mode: lexical", 1)[1]
assert "Segment trees" in lexical_tree and "binary search trees" in lexical_tree
assert "algorithmic" in lexical_tree
assert " us]" in run.stdout

env = os.environ.copy()
env["INDEXRA_MODEL_DIR"] = os.path.join(os.path.dirname(exe), "missing-model-for-test")
fallback = subprocess.run([exe], input="tree\n/exit\n", text=True, capture_output=True, timeout=30, env=env)
assert fallback.returncode == 0 and "Search mode: lexical" in fallback.stdout, fallback.stderr
assert "Segment trees" in fallback.stdout and "Semantic search unavailable" in fallback.stderr
