cmake_minimum_required(VERSION 3.20)
project(maby_yocto NONE)

function(maby_yocto_image name board os image)
    set(deploy ${CMAKE_BINARY_DIR}/${board}_${os}/tmp/deploy)

    add_custom_target(build_${name}_image
        COMMAND ${CMAKE_SOURCE_DIR}/build.sh ${CMAKE_BINARY_DIR} ${board} ${os}
        USES_TERMINAL VERBATIM
    )
    add_custom_target(build_${name}_sdk
        COMMAND ${CMAKE_SOURCE_DIR}/build.sh ${CMAKE_BINARY_DIR} ${board} ${os} build -c populate_sdk
        USES_TERMINAL VERBATIM
    )
    add_custom_target(flash_${name}_image
        COMMAND ${CMAKE_SOURCE_DIR}/flash.sh
                ${deploy}/images/raspberrypi4-64/${image}-raspberrypi4-64.rootfs.wic.bz2
                build_${name}_image
        USES_TERMINAL VERBATIM
    )
endfunction()

maby_yocto_image(rpi4_linux         dev linux      maby-image-std)
maby_yocto_image(rpi4_preempt_rt    dev preempt_rt maby-image-rt)
maby_yocto_image(rpi4_xenomai       dev xenomai    maby-image-xeno)
maby_yocto_image(rpi4_cm_linux      cm  linux      maby-image-std)
maby_yocto_image(rpi4_cm_preempt_rt cm  preempt_rt maby-image-rt)
