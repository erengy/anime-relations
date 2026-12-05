add_library(anime-relations INTERFACE)

target_compile_features(anime-relations INTERFACE cxx_std_23)

target_sources(anime-relations PUBLIC
	FILE_SET HEADERS
		BASE_DIRS ${CMAKE_CURRENT_LIST_DIR}
		FILES anime_relations.hpp
)
