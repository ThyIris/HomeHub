savedcmd_LightStrip_driver.mod := printf '%s\n'   light_strip.o | awk '!x[$$0]++ { print("./"$$0) }' > LightStrip_driver.mod
