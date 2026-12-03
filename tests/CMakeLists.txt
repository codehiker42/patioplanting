include(FetchContent)
FetchContent_Declare(
	googletest
	URL
	https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

function(add_gtest targetName)
	add_executable(${targetName} ${ARGN})

	target_link_libraries(${targetName}
		PUBLIC pp1CompilerOps
		PRIVATE
			GTest::gtest_main
			GTest::gmock_main
	)

	target_include_directories(${targetName} PRIVATE ../include ./)

	gtest_discover_tests(${targetName})
endfunction()

set(SRC "../src")

add_gtest(domain_test domain_test.cc)
add_gtest(arraydata_test arraydata_test.cc)
add_gtest(array_test array_test.cc)
add_gtest(index_test index_test.cc)