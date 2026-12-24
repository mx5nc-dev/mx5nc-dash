#!/bin/sh
# Example boot script.
#
# See "BOOT SCRIPTS" in initramfs-tools(7) for details.

PREREQ=""
prereqs()
{
    echo "$PREREQ"
}
case $1 in
prereqs)
    prereqs
    exit 0
    ;;
esac

. /scripts/local
. /scripts/functions
# Begin real processing below this line


echo "--------Starting Dashboard---------"
