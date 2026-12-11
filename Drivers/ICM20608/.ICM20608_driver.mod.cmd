savedcmd_ICM20608_driver.mod := printf '%s\n'   icm20608.o | awk '!x[$$0]++ { print("./"$$0) }' > ICM20608_driver.mod
