savedcmd_DHT11_driver.mod := printf '%s\n'   dht11.o | awk '!x[$$0]++ { print("./"$$0) }' > DHT11_driver.mod
