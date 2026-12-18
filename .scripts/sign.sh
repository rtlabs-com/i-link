#!/bin/bash

# Disable wildcard expansion in this script
set -o noglob

usage()
{
    echo "Usage: $0"
    exit
}

replace()
{
    # Find matching filenames containing license
    files=$(git ls-files $@ | xargs grep -l -e "$MATCH1" -e "$MATCH2")

    # Replace header in files
    for f in $files; do
        echo "$HEADER" > $f.tmp
        sed '1,/\*\//d' $f >> $f.tmp
        mv $f.tmp $f
    done
}

[ "$#" -ne 0 ] && usage

MATCH1="This software is dual-licensed"
MATCH2="BEGIN PGP"

# Slurp license (NOTE: LICENSE.md.in could be a template transformed by e.g. sed)
LICENSE=$(cat LICENSE.md.in)

# Replace C headers
HEADER=$'/*\n'"$LICENSE"$'\n*/'
replace \*.[ch] \*.cpp \*.h.in

# Replace cmake headers
HEADER=$'#[[\n'"$LICENSE"$'\n]]#*/'
replace \*CMakeLists.txt \*.cmake

# Update LICENSE file
echo "$LICENSE" > LICENSE.md
