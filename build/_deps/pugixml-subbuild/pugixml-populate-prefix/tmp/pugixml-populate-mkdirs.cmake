# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-src")
  file(MAKE_DIRECTORY "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-src")
endif()
file(MAKE_DIRECTORY
  "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-build"
  "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-subbuild/pugixml-populate-prefix"
  "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-subbuild/pugixml-populate-prefix/tmp"
  "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-subbuild/pugixml-populate-prefix/src/pugixml-populate-stamp"
  "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-subbuild/pugixml-populate-prefix/src"
  "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-subbuild/pugixml-populate-prefix/src/pugixml-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-subbuild/pugixml-populate-prefix/src/pugixml-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/Users/arshitkulshrestha/Documents/dsa/MyWeatherApp/build/_deps/pugixml-subbuild/pugixml-populate-prefix/src/pugixml-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
