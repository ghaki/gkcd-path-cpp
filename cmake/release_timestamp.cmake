# Invoked by the release_stamp custom target on every build.
# Variables passed in: SRC (template), DST (output path).

string(TIMESTAMP GKCD_COMMON_RELEASE "%Y-%m-%dT%H:%M:%SZ" UTC)

cmake_host_system_information(RESULT _sysname  QUERY OS_NAME)
cmake_host_system_information(RESULT _sysarch  QUERY OS_PLATFORM)
set(GKCD_COMMON_PLATFORM "${_sysname}-${_sysarch}")

configure_file("${SRC}" "${DST}" @ONLY)
