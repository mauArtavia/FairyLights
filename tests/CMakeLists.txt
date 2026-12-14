# Each unit test executable covers one component through its public API,
# without initializing SDL, and is registered as one CTest test.
function(fairy_lights_add_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE FairyLightsCore)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS unit)
endfunction()

fairy_lights_add_test(LanternTests)
fairy_lights_add_test(LightingSystemTests)
fairy_lights_add_test(InteractionSystemTests)
fairy_lights_add_test(InteractiveObjectsTests)

# Integration tests drive the real Game frame by frame, with SDL's dummy
# video driver and the software renderer, so they need no display or GPU.
add_executable(GameIntegrationTests GameIntegrationTests.cpp)
target_link_libraries(GameIntegrationTests PRIVATE FairyLightsCore)
add_test(NAME GameIntegrationTests COMMAND GameIntegrationTests)
set_tests_properties(GameIntegrationTests PROPERTIES LABELS integration)
