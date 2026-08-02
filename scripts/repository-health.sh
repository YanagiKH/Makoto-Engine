#!/bin/sh
set -eu

failed=0

if grep -RIn --exclude-dir=.git --exclude='*.png' --exclude='*.ico' '[[:blank:]]$' \
    CMakeLists.txt include src tests examples integrations docs packaging scripts .github \
    README.md CHANGELOG.md CONTRIBUTING.md SECURITY.md 2>/dev/null; then
    printf '%s\n' "Trailing whitespace found" >&2
    failed=1
fi

for script in scripts/*.sh packaging/linux/*.sh; do
    sh -n "$script"
done

for workflow in .github/workflows/*.yml; do
    if grep -q "$(printf '\t')" "$workflow"; then
        printf '%s\n' "Tab indentation found in $workflow" >&2
        failed=1
    fi
done

if [ ! -f LICENSE ] || [ ! -f SECURITY.md ] || [ ! -f .github/dependabot.yml ]; then
    printf '%s\n' "Required repository policy files are missing" >&2
    failed=1
fi

exit "$failed"
