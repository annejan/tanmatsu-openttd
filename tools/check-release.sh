#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# A release must not hold the debugging aids or a test folder. Stops with 1
# and says which. ("! grep" in a CI step does not do that: "set -e" ignores a
# command after "!".)
#
#   tools/check-release.sh <the app's .bin> <openttd.plg>
set -euo pipefail
APP=$1
PLG=$2
bad=0
refuse() { # <text> <file> <what it means>
    if grep -a -q -- "$1" "$2"; then
        echo "check-release: $2 holds \"$1\": $3"
        bad=1
    fi
}
refuse "autotest.txt" "$APP" "the app is a debug build (it reads a test's time limit)"
refuse "script.txt" "$PLG" "the engine is a debug build (it reads a test script)"
refuse "openttd-test" "$APP" "the app was built with GAME_FOLDER, for a test folder"
if [ $bad -ne 0 ]; then
    exit 1
fi
echo "check-release: no debugging aid and no test folder in $APP and $PLG"
