add_executable(AthCoreTests
  CoreTests.cpp
  ${CMAKE_SOURCE_DIR}/Engine/Source/Runtime/Core/Tests/StringTest.cpp
  ${CMAKE_SOURCE_DIR}/Engine/Source/Runtime/Engine/Tests/LevelTest.cpp)
target_include_directories(AthCoreTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(AthCoreTests PRIVATE AthEngine AthChaos AthNetCore AthPak AthCore)
add_test(NAME AthCoreTests COMMAND AthCoreTests)

if(WIN32)
  set_tests_properties(AthCoreTests PROPERTIES TIMEOUT 120)
endif()
