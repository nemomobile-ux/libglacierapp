# Runs APP with QML and passes when it exits with code 1; a crash gives a signal name instead of a number.
execute_process(COMMAND ${APP} ${QML} RESULT_VARIABLE result)
if(NOT result STREQUAL "1")
    message(FATAL_ERROR "Expected exit code 1, got: ${result}")
endif()
