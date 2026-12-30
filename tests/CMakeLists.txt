add_executable(teststeps-app teststeps-app.cpp)
target_link_libraries(teststeps-app
    Qt6::Gui
    Qt6::Quick
    Glacier::App)
# Apps such as glacier-camera build without the Qt keywords
target_compile_definitions(teststeps-app PRIVATE QT_NO_KEYWORDS)

function(add_steps_test NAME)
    add_test(NAME ${NAME}
        COMMAND teststeps-app ${CMAKE_CURRENT_SOURCE_DIR}/teststeps.qml)
    set(ENVIRONMENT
        QT_QPA_PLATFORM=offscreen
        GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/${NAME}.steps
        GLACIER_TEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/shots)
    set_tests_properties(${NAME} PROPERTIES
        ENVIRONMENT "${ENVIRONMENT}"
        TIMEOUT 30)
endfunction()

add_steps_test(teststeps-pass)
add_steps_test(teststeps-expect-fails)
add_steps_test(teststeps-waitfor-fails)
set_tests_properties(teststeps-expect-fails teststeps-waitfor-fails PROPERTIES WILL_FAIL TRUE)

add_test(NAME teststeps-shot-saved
    COMMAND ${CMAKE_COMMAND} -E md5sum ${CMAKE_CURRENT_BINARY_DIR}/shots/form.png)
set_tests_properties(teststeps-shot-saved PROPERTIES DEPENDS teststeps-pass)

# A QML file that fails to load: the app must exit with code 1, not crash
add_test(NAME showwindow-load-failure
    COMMAND ${CMAKE_COMMAND} -DAPP=$<TARGET_FILE:teststeps-app> -DQML=${CMAKE_CURRENT_SOURCE_DIR}/broken.qml
        -P ${CMAKE_CURRENT_SOURCE_DIR}/expect-exit-code.cmake)
set_tests_properties(showwindow-load-failure PROPERTIES
    ENVIRONMENT QT_QPA_PLATFORM=offscreen
    TIMEOUT 30)

add_executable(single-instance-app single-instance-app.cpp)
target_compile_definitions(single-instance-app PRIVATE SINGLE_INSTANCE_QML="${CMAKE_CURRENT_SOURCE_DIR}/single-instance.qml")
target_link_libraries(single-instance-app
    Qt6::Gui
    Qt6::Quick
    Glacier::App)

add_test(NAME single-instance
    COMMAND dbus-run-session -- ${CMAKE_CURRENT_SOURCE_DIR}/single-instance.sh $<TARGET_FILE:single-instance-app>
        ${CMAKE_CURRENT_SOURCE_DIR}/single-instance.steps)
set_tests_properties(single-instance PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DCONF_PROFILE=/dev/null"
    TIMEOUT 60)

add_test(NAME single-instance-hung
    COMMAND dbus-run-session -- ${CMAKE_CURRENT_SOURCE_DIR}/single-instance-hung.sh $<TARGET_FILE:single-instance-app>
        ${CMAKE_CURRENT_SOURCE_DIR}/single-instance-hung.steps)
set_tests_properties(single-instance-hung PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DCONF_PROFILE=/dev/null"
    TIMEOUT 60)

# The window and its render thread end when the app quits, not during the exit handlers
add_executable(quit-app quit-app.cpp)
target_link_libraries(quit-app
    Qt6::Gui
    Qt6::Quick
    Glacier::App)

add_test(NAME quit-deletes-window
    COMMAND quit-app ${CMAKE_CURRENT_SOURCE_DIR}/teststeps.qml)
set(ENVIRONMENT
    QT_QPA_PLATFORM=offscreen
    DCONF_PROFILE=/dev/null
    GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/teststeps-pass.steps
    GLACIER_TEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/quit-shots)
set_tests_properties(quit-deletes-window PROPERTIES
    ENVIRONMENT "${ENVIRONMENT}"
    TIMEOUT 30)
