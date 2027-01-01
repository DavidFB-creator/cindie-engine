#!/usr/bin/env bash
# Puts all the code in the same format. Needs uv, which brings clang-format.
set -euo pipefail
cd "$(dirname "$0")/.."
find src modules tests tools examples -name "*.[ch]" -not -path "*/shaders/*" -not -name "*.vulkan.h" -print0 | xargs -0 uvx --from clang-format clang-format -i
