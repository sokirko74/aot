declare_cmake_min_version()

# http servers use the header-only cpp-httplib (nlp_base/contrib/httplib)
find_package(Threads REQUIRED)

add_subdirectory (AotRuDaemon)
