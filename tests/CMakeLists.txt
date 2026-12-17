# Cada prueba es un ejecutable que devuelve 0 si todo salio bien.
function(add_sim_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE simcore)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_sim_test(test_smoke)
add_sim_test(test_bestfit)
add_sim_test(test_buddy)
add_sim_test(test_roundrobin)
add_sim_test(test_generator)
add_sim_test(test_config)
add_sim_test(test_simulator)
