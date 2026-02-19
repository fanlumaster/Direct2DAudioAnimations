cmake_minimum_required(VERSION 3.25.0)
project(Direct2DAudioAnimations VERSION 1.0)

# specify the C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)


add_definitions(
    /D_UNICODE=1
    /DUNICODE=1
)

include_directories("./includes/")

set(HEADER_FILES
    ./includes/main.h
)

set(SRC_FILES
    ./src/main.cpp
)

add_executable(Direct2DAudioAnimations WIN32
    ${HEADER_FILES} 
    ${SRC_FILES}
)

target_include_directories(Direct2DAudioAnimations
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/includes
)

# target_link_libraries(Direct2DAudioAnimations
#     d3d12.lib
#     dxgi.lib
#     dxguid.lib
# )
