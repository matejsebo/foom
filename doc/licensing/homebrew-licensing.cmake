#
#    Copyright 2026 Matej Šebo
#    
#    This file is part of FOOM.
# 
#    FOOM is free software: you can redistribute it and/or modify
#    it under the terms of the GNU General Public License as published by
#    the Free Software Foundation, either version 3 of the License, or
#    (at your option) any later version.
# 
#    FOOM is distributed in the hope that it will be useful,
#    but WITHOUT ANY WARRANTY; without even the implied warranty of
#    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#    GNU General Public License for more details.
# 
#    You should have received a copy of the GNU General Public License
#    along with FOOM.  If not, see <http://www.gnu.org/licenses/>.


# A package for macOS which is built with the libraries of Homebrew brings
# them along in the bundle. Which ones, is known only when the package is put
# together: the libraries which the program names bring their own. So the list
# is written then. homebrew-bundled.cmake looks up the formula of every file
# which was bundled, copies the licence files which Homebrew installed with
# that formula into the documentation and writes bundled-libraries.html, to
# which the licensing page links.

find_program(HOMEBREW_EXECUTABLE NAMES brew)
if(NOT HOMEBREW_EXECUTABLE)
	message(FATAL_ERROR "LICENSING_PROVIDER=homebrew needs brew, which was not found")
endif()
execute_process(
  COMMAND "${HOMEBREW_EXECUTABLE}" --prefix
  OUTPUT_VARIABLE homebrew_prefix
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
  COMMAND "${HOMEBREW_EXECUTABLE}" --cellar
  OUTPUT_VARIABLE homebrew_cellar
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT IS_DIRECTORY "${homebrew_cellar}")
	message(FATAL_ERROR "LICENSING_PROVIDER=homebrew: brew names no folder of its formulas (${homebrew_cellar})")
endif()

# What is compiled into the program keeps the notice of its sources.
# The other components come with the bundle and are listed with it.
set(homebrew_components ${third_party_components})
foreach(component ${homebrew_components})
	if(NOT DEFINED explicit_copyright_${component})
		list(REMOVE_ITEM third_party_components ${component})
	endif()
endforeach()

set(third_party_copyright
  "  <li><a href=\"bundled-libraries.html\">The libraries which this package brings along</a>, each with its version and its licence</li>"
)

configure_file("homebrew-bundled.cmake.in" "homebrew-bundled.cmake" @ONLY)
install(SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/homebrew-bundled.cmake")
