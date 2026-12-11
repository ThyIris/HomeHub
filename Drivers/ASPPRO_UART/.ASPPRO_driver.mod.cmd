savedcmd_ASPPRO_driver.mod := printf '%s\n'   asppro_uart.o | awk '!x[$$0]++ { print("./"$$0) }' > ASPPRO_driver.mod
