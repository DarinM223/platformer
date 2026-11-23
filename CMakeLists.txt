cmake_minimum_required(VERSION 3.28)
project(platformer)

include(FetchContent)

FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL
  GIT_TAG a962f40bbba175e9716557a25d5d7965f134a3d3 # 3.4.0
  GIT_SHALLOW TRUE
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(SDL3)

FetchContent_Declare(
  SDL3_image
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_image
  GIT_TAG 0891fc30428b518e7d018677bd6fa95c1a50f4c6 # 3.4.8
  GIT_SHALLOW TRUE
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(SDL3_image)

FetchContent_Declare(
  cbitset
  GIT_REPOSITORY https://github.com/lemire/cbitset
  GIT_TAG fb81e1529fbdf68e43bb7c6b255f7ac35b3328da # 0.3.0
  GIT_SHALLOW TRUE
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(cbitset)

FetchContent_Declare(
  cglm
  GIT_REPOSITORY https://github.com/recp/cglm
  GIT_TAG 1952042f2ca7ff7946a89772663fc833dc504063 # master
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(cglm)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

include_directories(
  ${OPENGL_INCLUDE_DIR}
  ${GLEW_INCLUDE_DIRS}
  include/
)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=address,leak,undefined")
set(CMAKE_C_STANDARD 11)
# Use this to avoid having to #undef NDEBUG in every file.
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(platformer-lib)
target_compile_options(platformer-lib PUBLIC -O2 -Wall -Wextra -Werror -Wpedantic -g)
target_link_libraries(platformer-lib PRIVATE SDL3::SDL3 SDL3_image::SDL3_image cbitset cglm ${OPENGL_LIBRARIES} ${GLEW_LIBRARIES})
target_sources(platformer-lib PRIVATE
  src/engine.c
  src/ecs.c
  src/shader.c
  src/tiles.c
)

add_executable(platformer)
target_compile_options(platformer PUBLIC -O2 -Wall -Wextra -Werror -Wpedantic -g)
target_link_libraries(platformer PRIVATE platformer-lib SDL3::SDL3 SDL3_image::SDL3_image cbitset cglm ${OPENGL_LIBRARIES} ${GLEW_LIBRARIES})
target_sources(platformer PUBLIC src/main.c)

enable_testing()

set(TestSources
  test/bitset.c
)
create_test_sourcelist(Tests test/CommonTests.c ${TestSources})
add_executable(platformer-tests)
target_compile_options(platformer-tests PUBLIC -Wall -Wextra -Werror -Wpedantic -g)
target_link_libraries(platformer-tests PRIVATE platformer-lib SDL3::SDL3 SDL3_image::SDL3_image cbitset cglm ${OPENGL_LIBRARIES} ${GLEW_LIBRARIES})
target_sources(platformer-tests PUBLIC ${Tests})
foreach(test ${TestSources})
  get_filename_component(TDir ${test} DIRECTORY)
  get_filename_component(TName ${test} NAME_WE)
  add_test(NAME ${TName} COMMAND platformer-tests ${TDir}/${TName})
endforeach()
