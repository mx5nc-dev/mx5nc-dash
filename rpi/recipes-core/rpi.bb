inherit image



WKS_FILE = "partition"

#IMAGE_INSTALL:append = " sshd-regen-keys"
IMAGE_PREINSTALL:append = " tree iproute2 iputils-ping console-setup keyboard-configuration console-common console-data  busybox-static zstd initramfs-tools ntp ssh vim i2c-tools"
#IMAGE_PREINSTALL:append = " fontconfig python3-pip python3 python3-evdev python3-can python3-gps python3-wrapt python3-numpy python3-pygame python3-dateutil "
IMAGE_PREINSTALL:append = " tcpdump can-utils python3-gps libgps-dev gpsd gpsd-tools kmscube libudev-dev"
IMAGE_PREINSTALL:append = " cmake build-essential git strace gdb "

require rootfs/postprocess.inc
require initramfs/generate.inc

image_postprocess_sshd_key_regen() {
   bbwarn "sshd-regen-keys forcefully disabled python"
}

do_rootfs_postprocess[nostamp] = "1"
