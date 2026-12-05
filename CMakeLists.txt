cmake_minimum_required(VERSION 3.23)

project(anime-relations
	DESCRIPTION "Anime relation data and parser"
	HOMEPAGE_URL https://github.com/erengy/anime-relations
	LANGUAGES CXX
)

add_subdirectory(include)

if (PROJECT_IS_TOP_LEVEL)
	add_subdirectory(test)

	enable_testing()
	add_test(NAME "Unit" COMMAND anime-relations-tests)
	add_test(NAME "Data" COMMAND anime-relations-tests --test-data ${CMAKE_CURRENT_LIST_DIR}/anime-relations.txt)
endif()
