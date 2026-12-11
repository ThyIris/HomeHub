### uboot 环境变量应额外修改为：

setenv bootcmd 'run findfdt;mmc dev ${mmcdev};mmc dev ${mmcdev};run loadimage;run loadfdt;setenv bootargs console=${console},${baudrate} root=/dev/mmcblk1p${rootfs_part} rootwait rw panic=5;bootz ${loadaddr} - ${fdt_addr};'

setenv altbootcmd 'run findfdt;mmc dev ${mmcdev};mmc dev ${mmcdev};ext4load mmc ${mmcdev}:4 ${loadaddr} ota_boot_backup/${image};ext4load mmc ${mmcdev}:4 ${fdt_addr} ota_boot_backup/${fdt_file};setenv bootargs console=${console},${baudrate} root=/dev/mmcblk1p${rootfs_part_backup} rootwait rw panic=5;bootz ${loadaddr} - ${fdt_addr};'