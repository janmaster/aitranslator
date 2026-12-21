# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "AITranslator_autogen"
  "CMakeFiles\\AITranslator_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\AITranslator_autogen.dir\\ParseCache.txt"
  )
endif()
