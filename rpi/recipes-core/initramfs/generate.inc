

do_create_rpi_initramfs () {

bbplain ">> Generating RPI initramfs"

local MY_filename=$(find ${IMAGE_ROOTFS} -name configs.ko.xz -print 2>/dev/null)
local MY_KERNEL_VERSION=$(basename $(find ${IMAGE_ROOTFS}/lib/modules -mindepth 1 -maxdepth 1 -type d))

bbplain ">> MY_filename=${MY_filename}"
bbplain ">> MY_KERNEL_VERSION=${MY_KERNEL_VERSION}"

sudo -s <<EOSUDO
${LAYERDIR_rpi}/recipes-core/initramfs/extract-ikconfig ${MY_filename} > ${IMAGE_ROOTFS}/boot/config-${MY_KERNEL_VERSION}

cp -prvf ${LAYERDIR_rpi}/recipes-core/initramfs/scripts ${IMAGE_ROOTFS}/usr/share/initramfs-tools/

EOSUDO

sudo -E chroot ${IMAGE_ROOTFS} bash -x << EOF

update-initramfs -c -k ${MY_KERNEL_VERSION}
cp "/boot/initrd.img-${MY_KERNEL_VERSION}" "/boot/initrd.img"
EOF


}
do_create_rpi_initramfs[network] = "${TASK_USE_SUDO}"

addtask do_create_rpi_initramfs before do_image_wic after do_rootfs_postprocess
do_create_rpi_initramfs[nostamp] = "1"
