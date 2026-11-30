file(GLOB checkpoints LIST_DIRECTORIES true CONFIGURE_DEPENDS
    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "[0-9]*")

foreach(checkpoint IN LISTS checkpoints)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${checkpoint}")
        # 递归：层级站（第 7 站起）在目录里带 framework/ platform/ 子目录，
# 红线「framework 里不出现 #include <windows.h>」靠目录结构立住。
file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${checkpoint}/*.cpp")

        if(sources)
            add_executable(bare_${checkpoint} WIN32 ${sources} app.manifest)
            # 层级站的 include 走「仓库根」口径：demo.cpp 与 platform/window.cpp
            # 都写 #include "platform/window.h"，以站点目录为根才都解析得到。
            target_include_directories(bare_${checkpoint} PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/${checkpoint}")
            set_target_properties(bare_${checkpoint} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
        endif()
    endif()
endforeach()
