cmake_minimum_required(VERSION 3.20)
project(c_memory_management C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(CTest)
enable_testing()

add_subdirectory(munit)

# Auto-find every exercise folder (any depth) that has a CMakeLists.txt.
# Works for structs/intro, pointers/basics, my-new-group/topic, etc.
# No edits needed when you add new groups — just add the folder + its CMakeLists.txt.
file(GLOB_RECURSE EXERCISE_CMAKES CONFIGURE_DEPENDS
  RELATIVE ${CMAKE_SOURCE_DIR} "*/CMakeLists.txt")
if(EXERCISE_CMAKES)
  list(SORT EXERCISE_CMAKES)
endif()
foreach(cmake_file IN LISTS EXERCISE_CMAKES)
  get_filename_component(exercise_dir "${cmake_file}" DIRECTORY)
  # Skip shared lib (already added above) and build/output dirs
  if(exercise_dir STREQUAL "munit"
     OR exercise_dir STREQUAL "build"
     OR exercise_dir MATCHES "^build/"
     OR exercise_dir MATCHES "^cmake-build"
     OR exercise_dir MATCHES "^\\.git")
    continue()
  endif()
  add_subdirectory(${exercise_dir})
endforeach()
