cmake_minimum_required(VERSION 3.22)

project(otaagent)

SET(CMAKE_C_COMPILER "arm-none-linux-gnueabihf-gcc")

SET(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin)
file(GLOB SRC ${CMAKE_CURRENT_SOURCE_DIR}/*.c ${CMAKE_CURRENT_SOURCE_DIR}/../common/*.c)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../common)
include_directories(/home/lqf/Linux/buildroot-2025.02.19/output/build/paho-mqtt-c-1.3.14/src) 
include_directories(/home/lqf/Linux/buildroot-2025.02.19/output/build/alsa-lib-1.2.13/include)

add_executable(otaagent ${SRC})

target_link_libraries(otaagent PRIVATE /home/lqf/nfsroot/rootfs/usr/lib/libcjson.so 
                                        /home/lqf/nfsroot/rootfs/usr/lib/libz.so 
                                        /home/lqf/nfsroot/rootfs/usr/lib/libsqlite3.so 
                                        /home/lqf/nfsroot/rootfs/usr/lib/libcrypto.so
                                        /home/lqf/nfsroot/rootfs/usr/lib/libssl.so
                                        /home/lqf/nfsroot/rootfs/usr/lib/libpaho-mqtt3cs.so
                                        /home/lqf/nfsroot/rootfs/usr/lib/libasound.so)