#!/usr/bin/env bash
set -euo pipefail
bash setup.sh
bash build.sh
ctest --test-dir build --output-on-failure
# Use the grader and public cases from the same course-materials revision.
export PYTHONPATH="$PWD/materials${PYTHONPATH:+:$PYTHONPATH}"
python3 -m grader validate .
python3 -m grader grade --submission . --suite materials/public-tests/suite.yaml --output /tmp/lab-grader-report
python3 tests/parallel_benchmark.py --compiler build/labc
