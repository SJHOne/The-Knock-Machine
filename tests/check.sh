#!/bin/sh
# Runs every check at once, from the project folder, after a build. Results go to build/checks.
L=build/checks; mkdir -p $L; V="$(pwd -W)/build/full/TheKnockMachine_artefacts/Release/VST3/The Knock Machine.vst3"; T=build/full/plugin_tests_artefacts/Release/plugin_tests.exe
r() { n=$1; shift; "$@" > "$L/$n.txt" 2>&1; echo "$n: exit $?"; }
r dsp build/full/Release/dsp_tests.exe & r plugin $T & r host build/full/host_test_artefacts/Release/host_test.exe "$V" & r pluginval tools/pluginval/pluginval.exe --strictness-level 10 --validate "$V" & r picture $T picture $L/window.png 1 & wait
grep -h FAIL $L/*.txt; tail -n 1 $L/pluginval.txt
