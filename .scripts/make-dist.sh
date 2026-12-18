#!/usr/bin/env bash

usage()
{
    echo "Usage: $0 <build folder>"
    exit
}

[ "$#" -ne 1 ] && usage

ROOT=$(git rev-parse --show-toplevel)
BUILD=$(readlink -f $1)

export STAGING=${BUILD}/dist

# Create staging area
rm -rf ${STAGING}
mkdir -p ${STAGING}

# Copy sources to staging area using git archive (including submodules)
git archive --format=tar --prefix=i-link/ HEAD | tar -x -C ${STAGING}
git submodule foreach --quiet 'git archive --format=tar --prefix=i-link/$displaypath/ HEAD | tar -x -C ${STAGING}'

pushd ${STAGING}/i-link >> /dev/null

# Replace headers
${ROOT}/.scripts/sign.sh
rm LICENSE.md.in

# Copy build artifacts to staging area
#cp ${BUILD}/docs/sphinx/latex/I-Link-User-Manual.pdf .

# Checksum all files
find . -type f -not -name MANIFEST.txt | xargs sha256sum > MANIFEST.txt

# Create distribution archive
cd ${STAGING}
rm -f i-link.zip
zip -rq i-link.zip i-link/

popd >> /dev/null
