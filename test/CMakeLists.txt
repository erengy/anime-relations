set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(anime-relations-tests
	main.cpp
)

target_link_libraries(anime-relations-tests PRIVATE
	anime-relations
)

if (MSVC)
	target_compile_options(anime-relations-tests PRIVATE
		/permissive-
		/utf-8
		/W4
		/Zc:__cplusplus
	)
else()
	target_compile_options(anime-relations-tests PRIVATE
		-Wall
		-Wextra
		-Wpedantic
	)
endif()
