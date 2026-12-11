savedcmd_BarrierDetect_driver.mod := printf '%s\n'   barrier_detect.o | awk '!x[$$0]++ { print("./"$$0) }' > BarrierDetect_driver.mod
