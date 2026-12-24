image_postprocess_add_default_configuration_files () {

## Copy configuration files

bbnote "- Copying custom default configuration files"


sudo -s <<'EOSUDO'

set -x

cd ${LAYERDIR_rpi}/recipes-core/rootfs
cp * ${IMAGE_ROOTFS}/ -prvf

mkdir -p ${IMAGE_ROOTFS}/var/data
mkdir -p ${IMAGE_ROOTFS}/mnt/extra

chown 0:0 ${IMAGE_ROOTFS}/etc -R

EOSUDO


sudo -E chroot ${IMAGE_ROOTFS} bash -x << 'EOF'

systemctl disable rpi-eeprom-update.service
systemctl disable sshswitch.service

systemctl mask man-db.timer
systemctl mask apt-daily.timer
systemctl mask apt-daily-upgrade.timer


systemctl disable systemd-tmpfiles-clean.timer systemd-tmpfiles-clean apt-daily.timer apt-daily-upgrade.timer
systemctl disable dphys-swapfile && rm /var/swap
systemctl disable bluetooth cron
systemctl mask systemd-update-utmp systemd-update-utmp-runlevel systemd-rfkill systemd-rfkill


systemctl enable getty@tty1.service

EOF


}

image_postprocess_add_default_configuration_files[network] = "${TASK_USE_SUDO}"
ROOTFS_POSTPROCESS_COMMAND:append = " image_postprocess_add_default_configuration_files "

