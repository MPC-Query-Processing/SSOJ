
# project(SSOJ - secure sampling over joins)

include_directories(${CMAKE_SOURCE_DIR}/SSOJ/)

#############################################
##                test file                ##
#############################################

add_executable(test
    test.cpp
    SSOJ.cpp
    Permutation.cpp
    PrefixSumCircuit.cpp
    sort.cpp
)

target_link_libraries(test com-psi)
target_link_libraries(test aby3-ML)
target_link_libraries(test com-psi_Tests)
target_link_libraries(test aby3_Tests)
target_link_libraries(test oc::tests_cryptoTools)

#############################################
##                demo file                ##
#############################################

add_executable(demo
    demo.cpp
    SSOJ.cpp
    Permutation.cpp
    PrefixSumCircuit.cpp
    sort.cpp
)

target_link_libraries(demo com-psi)
target_link_libraries(demo aby3-ML)
target_link_libraries(demo com-psi_Tests)
target_link_libraries(demo aby3_Tests)
target_link_libraries(demo oc::tests_cryptoTools)
