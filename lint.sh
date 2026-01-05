#!/bin/bash

# lint.sh - Run clang-tidy on the project with C++23 and modernize checks

set -e

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${PROJECT_ROOT}/build"
COMPILE_DB="${BUILD_DIR}/compile_commands.json"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${YELLOW}=== Running clang-tidy ===${NC}"

# Check if compile_commands.json exists
if [[ ! -f "$COMPILE_DB" ]]; then
    echo -e "${RED}Error: compile_commands.json not found at $COMPILE_DB${NC}"
    echo "Please run CMake first:"
    echo "  mkdir -p build"
    echo "  cd build"
    echo "  cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON .."
    exit 1
fi

# Find all C++ source files
SOURCE_FILES=$(find "$PROJECT_ROOT" \
    -type f \( -name "*.cpp" -o -name "*.cc" -o -name "*.cxx" -o -name "*.h" -o -name "*.hpp" \) \
    -not -path "$BUILD_DIR/*" \
    -not -path "*/.git/*" \
    -not -path "*/third_party/*")

if [[ -z "$SOURCE_FILES" ]]; then
    echo -e "${YELLOW}No source files found to lint${NC}"
    exit 0
fi

# Run clang-tidy with checks derived from .clangd configuration
# Checks: clang-analyzer-*, modernize-*, performance-*
echo -e "${YELLOW}Linting files...${NC}"
clang-tidy \
    -p="$COMPILE_DB" \
    --checks='clang-analyzer-*,modernize-*,performance-*' \
    --extra-arg='-std=c++23' \
    $SOURCE_FILES

RESULT=$?

if [[ $RESULT -eq 0 ]]; then
    echo -e "${GREEN}=== Linting complete - No issues found ===${NC}"
else
    echo -e "${RED}=== Linting complete - Issues found ===${NC}"
fi

exit $RESULT
