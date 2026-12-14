message(STATUS "Configuring XWCToolkit utilities...")

# Each utility can be left out of the build with -DXWCTK_BUILD_<utility>=OFF (its tests are then left out too).
set(XWCTK_UTILITIES cursesINDI logdump logsurgeon shmimDelta shmimInfo shmimLat shmimPlot xrif2fits xrif2shmim xindiserver)
foreach(utility IN LISTS XWCTK_UTILITIES)
    option(XWCTK_BUILD_${utility} "Build the ${utility} utility" ON)
    if(XWCTK_BUILD_${utility})
        add_subdirectory(${utility})
    else()
        message(STATUS "Utility not built (XWCTK_BUILD_${utility}=OFF): ${utility}")
    endif()
endforeach()

message(STATUS "XWCToolkit utilities configuration complete")