savedcmd_MQ2_driver.mod := printf '%s\n'   mq2.o | awk '!x[$$0]++ { print("./"$$0) }' > MQ2_driver.mod
