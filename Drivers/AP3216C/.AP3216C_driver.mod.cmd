savedcmd_AP3216C_driver.mod := printf '%s\n'   ap3216c.o | awk '!x[$$0]++ { print("./"$$0) }' > AP3216C_driver.mod
