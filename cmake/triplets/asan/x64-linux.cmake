# ROCLIC
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)

# ROCLIC
# The transport otherwise disables RTTI and UBSan cannot validate its virtual interfaces.
if(PORT STREQUAL "gamenetworkingsockets")
    list(APPEND VCPKG_CMAKE_CONFIGURE_OPTIONS_DEBUG "-DSANITIZE_UNDEFINED=ON")
endif()
# ROCLIC
