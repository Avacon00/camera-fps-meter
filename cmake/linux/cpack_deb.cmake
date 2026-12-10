# CPack hook for Debian binary packages.
# Runs dpkg-shlibdeps against the built plugin module and rewrites Qt 6 package
# dependencies as alternatives so a .deb built on Ubuntu 24.04 / Debian 13
# (libqt6gui6t64, libqt6widgets6t64) also installs cleanly on Ubuntu 26.04 /
# Pop!_OS 26.04 (where those packages were renamed back to libqt6gui6 and
# libqt6widgets6 without Provides).

if(CPACK_GENERATOR STREQUAL "DEB" AND CPACK_INSTALL_CMAKE_PROJECTS)
  list(GET CPACK_INSTALL_CMAKE_PROJECTS 0 _cfm_build_dir)
  set(_cfm_so "${_cfm_build_dir}/${CPACK_PACKAGE_NAME}.so")
  if(NOT EXISTS "${_cfm_so}" AND CPACK_BUILD_CONFIG)
    set(_cfm_so "${_cfm_build_dir}/rundir/${CPACK_BUILD_CONFIG}/${CPACK_PACKAGE_NAME}.so")
  endif()

  find_program(_cfm_shlibdeps dpkg-shlibdeps)
  if(_cfm_shlibdeps AND EXISTS "${_cfm_so}")
    set(_cfm_tmp "${_cfm_build_dir}/_cpack_shlibdeps")
    file(REMOVE_RECURSE "${_cfm_tmp}")
    file(MAKE_DIRECTORY "${_cfm_tmp}/debian")
    file(WRITE "${_cfm_tmp}/debian/control" "")
    execute_process(
      COMMAND "${_cfm_shlibdeps}" --ignore-missing-info -O "${_cfm_so}"
      WORKING_DIRECTORY "${_cfm_tmp}"
      RESULT_VARIABLE _cfm_res
      OUTPUT_VARIABLE _cfm_out
      ERROR_QUIET
      OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    file(REMOVE_RECURSE "${_cfm_tmp}")

    if(_cfm_res EQUAL 0 AND _cfm_out MATCHES "shlibs:Depends=(.+)")
      set(_cfm_deps "${CMAKE_MATCH_1}")
      # Drop unversioned obs-studio from shlibdeps; obs-studio (>= 33~) is prepended below.
      string(REGEX REPLACE "(^|, )obs-studio( \\([^)]+\\))?" "" _cfm_deps "${_cfm_deps}")
      string(REGEX REPLACE "^, +" "" _cfm_deps "${_cfm_deps}")
      # libqt6core6t64 kept the t64 name in Ubuntu 26.04; other Qt 6 modules dropped t64.
      string(REGEX REPLACE "libqt6core6(t64)? \\(([^)]+)\\)" "__CFM_QTCORE__ (\\2)" _cfm_deps "${_cfm_deps}")
      string(
        REGEX REPLACE
        "libqt6([a-z0-9-]+)6(t64)? \\(([^)]+)\\)"
        "libqt6\\16 (\\3) | libqt6\\16t64 (\\3)"
        _cfm_deps
        "${_cfm_deps}"
      )
      string(
        REGEX REPLACE
        "__CFM_QTCORE__ \\(([^)]+)\\)"
        "libqt6core6t64 (\\1) | libqt6core6 (\\1)"
        _cfm_deps
        "${_cfm_deps}"
      )

      set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
      if(_cfm_deps)
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "obs-studio (>= 33~), ${_cfm_deps}")
      else()
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "obs-studio (>= 33~)")
      endif()
    endif()
  endif()
endif()
