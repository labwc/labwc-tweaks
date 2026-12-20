#!/bin/sh
suppressions="\
	--suppress=missingIncludeSystem \
	--suppress=variableScope \
	--suppress=uninitvar \
	--suppress=normalCheckLevelMaxBranches \
	--suppress=constParameter \
	--suppress=constParameterPointer \
	--suppress=constVariablePointer \
	--suppress=staticFunction:src/ \
	--suppress=nullPointerOutOfMemory:src/common/parse-double.c \
	--suppress=unusedFunction"

enable="\
	--enable=warning \
	--enable=style \
	--enable=performance \
	--enable=portability \
	--enable=information \
	--enable=missingInclude"

# When the whole program is scanned, we can also check for unused functions
test $# -eq 0 && enable="${enable} --enable=unusedFunction"

if test $# -eq 0; then
	h=$(find src/ -name "*.h" | tr '\n' ' ')
	c=$(find src/ -name "*.cpp" | tr '\n' ' ')
	files="$c"
else
	files="$@"
fi

cppcheck \
	--inconclusive \
	-DVERSION=3.4 \
	-I src/ \
	--std=c++20 \
	--library=/usr/share/cppcheck/cfg/gnu.cfg \
	--quiet \
	${enable} \
	${suppressions} \
	${files} \
	2>&1 \
	| grep -v 'Unmatched suppression'

