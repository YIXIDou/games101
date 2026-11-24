foreach(threads IN ITEMS 1 4)
    execute_process(
        COMMAND "${RENDERER}" --width 32 --height 32 --spp 16
            --threads ${threads} --seed 10107 --output "thread-test-${threads}.ppm"
        WORKING_DIRECTORY "${RUN_DIR}"
        RESULT_VARIABLE status
        OUTPUT_VARIABLE output
        ERROR_VARIABLE errors
        TIMEOUT 25)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "${threads}-thread render failed: ${status}\n${output}\n${errors}")
    endif()
    file(SHA256 "${RUN_DIR}/thread-test-${threads}.ppm" hash_${threads})
endforeach()
if(NOT hash_1 STREQUAL hash_4)
    message(FATAL_ERROR "Single-thread and four-thread pixels differ.")
endif()
message(STATUS "Single-thread and four-thread PPM files are byte-identical.")
