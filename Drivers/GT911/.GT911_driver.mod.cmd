savedcmd_GT911_driver.mod := printf '%s\n'   gt911.o | awk '!x[$$0]++ { print("./"$$0) }' > GT911_driver.mod
