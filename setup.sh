#!/usr/bin/env bash
# Fetch the pinned engine, UI and achievements checkouts.
set -euo pipefail
cd "$(dirname "$0")"
git submodule update --init --recursive
