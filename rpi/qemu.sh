#!/bin/bash


SCRIPT_NAME="$(basename $0 .sh)"
DIR_PROJECT="$(readlink -f $(dirname $0))"
DIR_PARENT="$(readlink -f $(dirname $0)/..)"

MAINYAML=${DIR_PROJECT}/rpi.yml

if [ ! -e ${MAINYAML} ]; then
    echo "ERROR : cannot find ${MAINYAML}"
    exit 1
fi    
    
MACHINE=$(yq -r '.machine' ${MAINYAML})
TARGET=$(yq -r '.target' ${MAINYAML})
DISTRO=$(yq -r '.distro' ${MAINYAML})

cd ${DIR_PARENT}/output/build/tmp/deploy/images/${MACHINE}

IMG=${TARGET}-${DISTRO}-${MACHINE}.wic


if [ ! -e $IMG ]; then
    echo "ERROR: cannot find main image file ${IMG}"
    exit 1
fi

cp $IMG $IMG.work
qemu-img resize -f raw $IMG.work 4G

ls -l

QEMU_MACHINE="raspi3b"
QEMU_CPU="cortex-a53"
QEMU_DTB="bcm2710-rpi-3-b-plus.dtb"
QEMU_KERNEL="kernel8.img"
QEMU_INITRD="initrd.img"

echo "Extracting DTB and Kernel from image"

LOOPDEV=$(sudo losetup --show -P -f ${IMG}.work )

if [ -z ${LOOPDEV} ]; then
    echo "ERROR : cannot mount loop device for ${IMG}.work "
    exit 1
fi

if [ ! -e ${LOOPDEV}p1 ]; then
    echo "ERROR : cannot find first partition ${LOOPDEV}p1"
    exit 1
fi

TMPDIR=$(mktemp -d)
sudo mount ${LOOPDEV}p1 ${TMPDIR}

cp -v ${TMPDIR}/${QEMU_KERNEL} .
cp -v ${TMPDIR}/${QEMU_DTB} .
cp -v ${TMPDIR}/${QEMU_INITRD} .

sync

sudo umount ${TMPDIR}
sudo losetup -d ${LOOPDEV}

echo "Please wait ~5-10s for qemu ${QEMUMACHINE} to bootup..."

WORKDIR="$(mktemp -d)"


	QEMUIFUP=$WORKDIR/scripts/qemu-ifup
	QEMUIFUP2=$WORKDIR/scripts/qemu-ifup2
	mkdir -p $WORKDIR/scripts
	cat << 'EOF' > $QEMUIFUP
#!/bin/sh
set -x
DEV="$1"

DEVOUT="$(ip -o route get 8.8.8.8 | awk '{print $5;}')"

if [ -n "$DEV" ]; then

ip tuntap add $DEV mode tap user $(whoami)
ip link set $DEV up
ip addr add 192.168.1.1/24 dev $DEV

if [ ! -z "${DEVOUT}" ]; then
if ! iptables -t nat -S 2>&1 | fgrep -q --  '-A POSTROUTING -s 192.168.1.0/24 -o ${DEVOUT} -j MASQUERADE' ; then
iptables -t nat -A POSTROUTING -s 192.168.1.0/24 -o ${DEVOUT} -j MASQUERADE
fi
fi

if ! iptables -S 2>&1 | fgrep -q --  '-A FORWARD -i $DEV -j ACCEPT' ; then
iptables -A FORWARD -i $DEV -j ACCEPT
fi
if ! iptables -S 2>&1 | fgrep -q --  '-A FORWARD -o $DEV -j ACCEPT' ; then
iptables -A FORWARD -o $DEV -j ACCEPT
fi

exit 0   

else
echo "ERROR: no interface"
exit 1
fi 
EOF

chmod +x $QEMUIFUP


if [ -e ${QEMU_INITRD} ]; then
    WITH_QEMU_INITRD="-initrd ${QEMU_INITRD}"
else
    WITH_QEMU_INITRD=""
fi

sudo qemu-system-aarch64 -M ${QEMU_MACHINE} -cpu ${QEMU_CPU} -dtb ${QEMU_DTB} -kernel ${QEMU_KERNEL} ${WITH_QEMU_INITRD}  -drive file=${IMG}.work,id=sd,format=raw  -append "root=/dev/mmcblk0p2 rootfstype=ext4 rootwait net.ifnames=0" -m 1G -smp 4 -device usb-kbd -device usb-net,netdev=net0 -netdev tap,id=net0,script=$QEMUIFUP

rm -rf ${WORKDIR}
#rm -f ${IMG}.work

cd -