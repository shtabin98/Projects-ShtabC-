cmake_minimum_required(VERSION 3.20)
project(POSTGRES)

set(PostgreSQL_ROOT "C:/Program Files/PostgreSQL/18")
set(SKIP_BUILD_TEST ON)

add_executable(POSTGRES main.cpp)
add_subdirectory("C:/Обучение по С++/libpqxx-master" libpqxx-build)

target_compile_features(POSTGRES PRIVATE cxx_std_20)
target_link_libraries(POSTGRES PRIVATE pqxx)
