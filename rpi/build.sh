#!/bin/bash

SCRIPT_NAME="$(basename $0 .sh)"
DIR_PROJECT="$(readlink -f $(dirname $0))"
DIR_PARENT="$(readlink -f $(dirname $0)/..)"

MAINYAML=${DIR_PROJECT}/rpi.yml

KAS_CMD=build

function kas_add_volume()
{
	KAS_VOLUMES="${KAS_VOLUMES} --volume $1"
}

function add_kas_file()
{
	if [[ "${KAS_FILES}" = "" ]]; then
		KAS_FILES="$1"
	else
		KAS_FILES="${KAS_FILES}:$1"
	fi
}

kas_add_volume "${DIR_PARENT}/isar:/work/isar:ro"

KAS_FILES=""
add_kas_file "rpi.yml"


mkdir -p ../output

time KAS_WORK_DIR=../output ./kas-container -l debug --ssh-dir ${HOME}/.ssh --runtime-args "${KAS_VOLUMES}" --isar ${KAS_CMD} ${KAS_FILES}



MACHINE=$(yq -r '.machine' ${MAINYAML})
TARGET=$(yq -r '.target' ${MAINYAML})
DISTRO=$(yq -r '.distro' ${MAINYAML})

echo ""
echo "Artifacts in ${DIR_PARENT}/output/build/tmp/deploy/images/${MACHINE} :"
echo ""
ls -la ${DIR_PARENT}/output/build/tmp/deploy/images/${MACHINE}