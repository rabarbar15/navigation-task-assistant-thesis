# ---------------------------------------------------------------------------
# Author:      Dave Register
# ***************************************************************************
# - Copyright (C) 2010 by David S. Register                               *
# - This program is free software; you can redistribute it and/or modify  *
# - it under the terms of the GNU General Public License as published by  *
# - the Free Software Foundation; either version 2 of the License, or     *
# - (at your option) any later version.                                   *
# - *
# - This program is distributed in the hope that it will be useful,       *
# - but WITHOUT ANY WARRANTY; without even the implied warranty of        *
# - MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
# - GNU General Public License for more details.                          *
# - *
# - You should have received a copy of the GNU General Public License     *
# - along with this program; if not, write to the                         *
# - Free Software Foundation, Inc.,                                       *
# - 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301,  USA.             *
# ***************************************************************************

# define minimum cmake version
cmake_minimum_required(VERSION 3.10)
cmake_policy(SET CMP0003 NEW)
cmake_policy(SET CMP0005 NEW)
cmake_policy(SET CMP0011 NEW)

project(task_assistant_pi)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PACKAGE_NAME task_assistant_pi)
set(VERBOSE_NAME task_assistant)
set(TITLE_NAME "Navigation Task Assistant")
set(CPACK_PACKAGE_CONTACT "Pavel Kalian")

message(STATUS "*** Building ${PACKAGE_NAME} ***")

set(VERSION_MAJOR "1")
set(VERSION_MINOR "0")
set(VERSION_PATCH "3")
set(VERSION_DATE "07/01/2018")

if (NOT CMAKE_BUILD_TYPE)
  set(
    CMAKE_BUILD_TYPE Release CACHE STRING
    "Choose build type [None Debug Release RelWithDebInfo MinSizeRel]: " FORCE
  )
endif ()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

include("cmake/PluginConfigure.cmake")

if (PREFIX)
  set(CMAKE_INSTALL_PREFIX ${PREFIX})
endif ()

set(PARENT opencpn)
set(PREFIX_BIN bin)
set(PREFIX_INCLUDE include)
set(PREFIX_DATA share)
set(PREFIX_PARENTDATA ${PREFIX_DATA}/${PARENT})

include_directories(${CMAKE_SOURCE_DIR}/src)

# require proper c++ ADD_DEFINITIONS( "-Wall -ansi -pedantic
# -Wno-variadic-macros" ) TODO: Should we use  -fno-stack-protector IF NOT
# DEBUGGING CFLAGS="-O2 -march=native"

if (WIN32)
  add_definitions(-D__MSVC__)
  add_definitions(-D_CRT_NONSTDC_NO_DEPRECATE -D_CRT_SECURE_NO_DEPRECATE)
elseif ("${CMAKE_CXX_COMPILER_ID}" MATCHES "Clang|AppleClang")
  string(APPEND
    CMAKE_SHARED_LIBRARY_CREATE_CXX_FLAGS " -undefined dynamic_lookup"
  )
  add_compile_options("-Wall" "-g" "-fexceptions" "-fvisibility=hidden")
elseif ("${CMAKE_CXX_COMPILER_ID}" STREQUAL GNU)
  add_compile_options("-Wl,-Bsymbolic")
  add_compile_options("-Wl,--unresolved-symbols=ignore-in-shared-libs")
  add_compile_options("-Wall" "-g" "-fexceptions" "-fvisibility=hidden")
endif ()

set(BUILD_SHARED_LIBS TRUE)

# wxWidgets, Gettext and OpenGL are configured by
# cmake/PluginConfigure.cmake included above.

# require proper c++
# ADD_DEFINITIONS( "-Wall -ansi -pedantic -Wno-variadic-macros" )
# TODO: Should we use  -fno-stack-protector IF NOT
# DEBUGGING CFLAGS="-O2 -march=native"


# For convenience we define the sources as a variable. You can add header files
# and cpp/c files and CMake will sort them out

# Embed the importable JSON so the demo also works without external data files.
set(AURORA_DEMO_FILE "${CMAKE_CURRENT_SOURCE_DIR}/data/demo_aurora.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AURORA_DEMO_FILE}")
file(READ "${AURORA_DEMO_FILE}" AURORA_DEMO_JSON)
configure_file(cmake/DemoTaskData.h.in generated/DemoTaskData.h @ONLY)
include_directories("${CMAKE_CURRENT_BINARY_DIR}/generated")

set(PLUGIN_SOURCES
  # Główne pliki
  src/task_assistant_pi.cpp
  src/task_assistant_pi.h
  
  # Task
  src/task/SolutionValidator.cpp
  
  # Tool - podstawowe
  src/tool/Tool.h
  src/tool/ObservedPositionTool.cpp
  src/tool/ObservedPositionTool.h
  src/tool/CourseLineTool.cpp
  src/tool/NauticalDividerTool.cpp
  src/tool/NauticalDividerTool.h
  
  src/tool/render/GlLabelRenderer.cpp
  src/tool/PlottingTriangleTool.cpp
  src/tool/PlottingTriangleTool.h
  src/tool/BearingLineTool.cpp
  src/tool/BearingLineTool.h

  # Export
  src/export/ChartCaptureService.cpp
  src/export/ChartCaptureService.h
  src/export/TaskBoundsCaptureController.cpp
  src/export/TaskBoundsCaptureController.h
  src/export/TileChartExportController.cpp
  src/export/TileChartExportController.h
  src/export/ChartLayoutRenderer.cpp
  src/export/ChartLayoutRenderer.h
  src/export/PdfExportService.cpp
  src/export/PdfExportService.h

  # Navigation 
  src/navigation/NavigationEngine.cpp
  src/navigation/CoordinateFormatter.cpp
  src/navigation/CoordinateParser.cpp

  src/ui/TaskPanel.cpp
  src/ui/StepHistoryFrame.cpp
  src/ui/TaskDataFrame.cpp
  src/ui/TaskDescriptionFrame.h
  src/ui/TaskDescriptionFrame.cpp
  src/ui/TaskObjectsFrame.cpp
  src/ui/CalculationFormDialog.h
  src/ui/CalculationFormDialog.cpp

  src/task/TaskStepResolver.cpp
  src/task/TaskSession.cpp
  src/task/DemoTaskFactory.cpp
  src/task/TaskAreaRenderer.cpp
  src/task/MagneticVariationRoseRenderer.cpp
  src/task/JsonTaskLoader.cpp
  src/task/AcceptedRouteRenderer.cpp
  src/task/ReferenceSolutionRenderer.cpp
  src/task/ReferenceSolutionSelection.cpp
  src/task/ReferenceSolutionSelection.h
  src/task/AcceptedBearingRenderer.cpp
  src/task/AcceptedBearingRenderer.h
  src/task/PoiRenderer.cpp
  src/task/PoiRenderer.h

  src/task/JsonTaskSerializer.cpp
  src/task/JsonTaskSerializer.h

  src/taskcreator/TaskDraft.cpp
  src/taskcreator/TaskDraft.h
  src/taskcreator/TaskIdGenerator.cpp
  src/taskcreator/TaskIdGenerator.h
  src/taskcreator/TaskDraftValidator.cpp
  src/taskcreator/TaskDraftValidator.h
  src/taskcreator/TaskCreatorController.cpp
  src/taskcreator/TaskCreatorController.h
  src/taskcreator/TaskCreatorFrame.cpp
  src/taskcreator/TaskCreatorFrame.h
  src/taskcreator/TaskCreatorPreviewRenderer.cpp
  src/taskcreator/TaskCreatorPreviewRenderer.h
  src/taskcreator/pages/TaskMetaPage.cpp
  src/taskcreator/pages/TaskMetaPage.h
  src/taskcreator/pages/TaskNavigationPage.cpp
  src/taskcreator/pages/TaskNavigationPage.h
  src/taskcreator/pages/MagneticVariationEditor.cpp
  src/taskcreator/pages/MagneticVariationEditor.h
  src/taskcreator/pages/CompassDeviationEditor.cpp
  src/taskcreator/pages/CompassDeviationEditor.h
  src/taskcreator/pages/LeewayEditor.cpp
  src/taskcreator/pages/LeewayEditor.h
  src/taskcreator/pages/ChartAreaEditor.cpp
  src/taskcreator/pages/ChartAreaEditor.h
  src/taskcreator/pages/TaskMapPage.cpp
  src/taskcreator/pages/TaskMapPage.h
  src/taskcreator/pages/PoiEditor.cpp
  src/taskcreator/pages/PoiEditor.h
  src/taskcreator/navigation/NavigationValueSolver.cpp
  src/taskcreator/navigation/NavigationValueSolver.h
  src/taskcreator/dialogs/NavigationCalculationDialog.cpp
  src/taskcreator/dialogs/NavigationCalculationDialog.h
  src/taskcreator/pages/SolutionPositionEditor.cpp
  src/taskcreator/pages/SolutionPositionEditor.h
  src/taskcreator/pages/TaskReferenceSolutionPage.cpp
  src/taskcreator/pages/TaskReferenceSolutionPage.h
  src/taskcreator/pages/SolutionLegEditor.cpp
  src/taskcreator/pages/SolutionLegEditor.h
  src/taskcreator/pages/StudentStepEditor.cpp
  src/taskcreator/pages/StudentStepEditor.h
  src/taskcreator/pages/TaskStudentStepsPage.cpp
  src/taskcreator/pages/TaskStudentStepsPage.h
  src/taskcreator/pages/TaskReviewPage.cpp
  src/taskcreator/pages/TaskReviewPage.h
  src/taskcreator/NumericInputFilter.cpp
  src/taskcreator/NumericInputFilter.h
  src/taskcreator/controls/CoordinateInput.cpp
  src/taskcreator/controls/CoordinateInput.h
  src/taskcreator/pages/CalculationExpectedValueEditor.cpp
  src/taskcreator/pages/CalculationExpectedValueEditor.h
  src/taskcreator/TaskDraftSerializer.cpp
  src/taskcreator/TaskDraftSerializer.h
  src/taskcreator/TaskDraftLoader.cpp
  src/taskcreator/TaskDraftLoader.h
  src/task/BearingObservation.h
  src/navigation/BearingIntersectionCalculator.cpp
  src/navigation/BearingIntersectionCalculator.h
  src/navigation/magnetic/WmmMagneticModel.cpp
  src/navigation/magnetic/MagneticVariationResolver.cpp
  src/navigation/magnetic/MagneticVariationResolver.h
  src/navigation/compass/CompassDeviationResolver.cpp
  src/navigation/compass/CompassDeviationResolver.h
  src/navigation/course/CourseConversionSolver.cpp
  src/navigation/course/CourseConversionSolver.h
  src/navigation/leeway/LeewayResolver.cpp
  src/navigation/leeway/LeewayResolver.h
  src/navigation/magnetic/WmmMagneticModel.h
  src/navigation/magnetic/Wmm2025Coefficients.h
)


# ------------------------------------------------------------
# NOAA/NCEI World Magnetic Model 2025
# ------------------------------------------------------------

enable_language(C)

add_library(
  wmm2025_core
  STATIC
  third_party/wmm2025/GeomagnetismLibrary.c
)

set_target_properties(
  wmm2025_core
  PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)

target_include_directories(
  wmm2025_core
  PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/wmm2025
)

if(NOT MSVC)
  target_link_libraries(
    wmm2025_core
    PUBLIC
    m
  )
endif()

add_library(${PACKAGE_NAME} SHARED ${PLUGIN_SOURCES})

target_link_libraries(
  ${PACKAGE_NAME}
  PRIVATE
  wmm2025_core
)

if(MSVC)
  target_compile_options(${PACKAGE_NAME} PRIVATE /utf-8)
endif()

# OpenCPN expects a plugin DLL without a library prefix on Windows.
if(WIN32)
  set_target_properties(
    ${PACKAGE_NAME}
    PROPERTIES
      PREFIX ""
  )
endif()

# OpenCPN API import library is required by MSVC.
# Keep the existing macOS build unchanged.
if(WIN32)
  add_subdirectory(opencpn-libs/api-18)

  target_link_libraries(
    ${PACKAGE_NAME}
    PRIVATE
      ocpn::api
  )
endif()

target_compile_features(
  ${PACKAGE_NAME}
  PRIVATE
    cxx_std_17
)

find_package(
  nlohmann_json
  CONFIG
  QUIET
)

if(NOT nlohmann_json_FOUND)
  include(FetchContent)

  set(
    JSON_BuildTests
    OFF
    CACHE INTERNAL
    ""
  )

  FetchContent_Declare(
    nlohmann_json
    URL
      https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
  )

  FetchContent_MakeAvailable(
    nlohmann_json
  )
endif()

target_link_libraries(${PACKAGE_NAME} PRIVATE nlohmann_json::nlohmann_json)

if(NOT APPLE)
  target_link_libraries(${PACKAGE_NAME} PRIVATE ${wxWidgets_LIBRARIES})
endif()

if (APPLE)
    add_definitions(-DGL_SILENCE_DEPRECATION)
endif()

include("cmake/PluginInstall.cmake")

# PluginLocalization.cmake iterates over SRCS/HDRS to build POTFILES.in
set(SRCS ${PLUGIN_SOURCES})

include("cmake/PluginLocalization.cmake")
include("cmake/PluginPackage.cmake")

include(CTest)

if(BUILD_TESTING)
  add_executable(
    magnetic_variation_resolver_test
    tests/MagneticVariationResolverTest.cpp
    src/navigation/magnetic/MagneticVariationResolver.cpp
    src/navigation/NavigationEngine.cpp
  )

  target_include_directories(
    magnetic_variation_resolver_test
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    magnetic_variation_resolver_test
    PRIVATE
    ${wxWidgets_LIBRARIES}
  )

  add_test(
    NAME magnetic_variation_resolver_test
    COMMAND magnetic_variation_resolver_test
  )

  add_executable(
    compass_deviation_resolver_test

    tests/CompassDeviationResolverTest.cpp
    src/navigation/compass/CompassDeviationResolver.cpp
  )

  target_include_directories(
    compass_deviation_resolver_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    compass_deviation_resolver_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    compass_deviation_resolver_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME compass_deviation_resolver
    COMMAND compass_deviation_resolver_test
  )


  add_executable(
    course_conversion_solver_test

    tests/CourseConversionSolverTest.cpp
    src/navigation/course/CourseConversionSolver.cpp
    src/navigation/compass/CompassDeviationResolver.cpp
    src/navigation/leeway/LeewayResolver.cpp
    src/navigation/magnetic/MagneticVariationResolver.cpp
    src/navigation/NavigationEngine.cpp
  )

  target_include_directories(
    course_conversion_solver_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    course_conversion_solver_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    course_conversion_solver_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME course_conversion_solver
    COMMAND course_conversion_solver_test
  )


  add_executable(
    leeway_resolver_test

    tests/LeewayResolverTest.cpp
    src/navigation/leeway/LeewayResolver.cpp
  )

  target_include_directories(
    leeway_resolver_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    leeway_resolver_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    leeway_resolver_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME leeway_resolver
    COMMAND leeway_resolver_test
  )


  add_executable(
    wmm_magnetic_model_test
    tests/WmmMagneticModelTest.cpp
    src/navigation/magnetic/WmmMagneticModel.cpp
  )

  target_include_directories(
    wmm_magnetic_model_test
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/wmm2025
  )

  target_link_libraries(
    wmm_magnetic_model_test
    PRIVATE
    wmm2025_core
  )

  add_test(
    NAME wmm_magnetic_model_test
    COMMAND wmm_magnetic_model_test
  )

  add_executable(
    json_task_round_trip_test

    tests/JsonTaskRoundTripTest.cpp

    src/task/JsonTaskLoader.cpp
    src/task/JsonTaskSerializer.cpp
    src/task/TaskStepResolver.cpp

    src/taskcreator/TaskDraftLoader.cpp
    src/taskcreator/TaskDraftSerializer.cpp
  )

  target_include_directories(
    json_task_round_trip_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    json_task_round_trip_test
    PRIVATE
      nlohmann_json::nlohmann_json
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    json_task_round_trip_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME json_task_round_trip
    COMMAND
      json_task_round_trip_test
      ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/demo_three_step_task.json
  )

  add_test(
    NAME json_task_calculation_form_round_trip
    COMMAND
      json_task_round_trip_test
      ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/demo_calculation_form_task.json
  )

  add_executable(
    task_draft_test

    tests/TaskDraftTest.cpp
    src/taskcreator/TaskDraft.cpp
  )

  target_include_directories(
    task_draft_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    task_draft_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    task_draft_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME task_draft
    COMMAND task_draft_test
  )

  add_executable(
    task_id_generator_test

    tests/TaskIdGeneratorTest.cpp
    src/taskcreator/TaskIdGenerator.cpp
  )

  target_include_directories(
    task_id_generator_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    task_id_generator_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    task_id_generator_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME task_id_generator
    COMMAND task_id_generator_test
  )

  add_executable(
    task_draft_validator_test

    tests/TaskDraftValidatorTest.cpp
    src/taskcreator/TaskDraftValidator.cpp
    src/navigation/BearingIntersectionCalculator.cpp
  )

  target_include_directories(
    task_draft_validator_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    task_draft_validator_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    task_draft_validator_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME task_draft_validator
    COMMAND task_draft_validator_test
  )

  add_executable(
    task_creator_controller_test

    tests/TaskCreatorControllerTest.cpp

    src/task/JsonTaskLoader.cpp
    src/task/JsonTaskSerializer.cpp
    src/task/TaskStepResolver.cpp

    src/taskcreator/TaskDraft.cpp
    src/taskcreator/TaskIdGenerator.cpp
    src/taskcreator/TaskDraftValidator.cpp
    src/navigation/BearingIntersectionCalculator.cpp
    src/taskcreator/TaskCreatorController.cpp
  )

  target_sources(
    task_creator_controller_test
    PRIVATE
      ${CMAKE_SOURCE_DIR}/src/taskcreator/TaskDraftLoader.cpp
      ${CMAKE_SOURCE_DIR}/src/taskcreator/TaskDraftSerializer.cpp
  )

  target_include_directories(
    task_creator_controller_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    task_creator_controller_test
    PRIVATE
      nlohmann_json::nlohmann_json
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    task_creator_controller_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME task_creator_controller
    COMMAND
      task_creator_controller_test
      ${CMAKE_CURRENT_SOURCE_DIR}/src/examples/demo_three_step_task.json
  )

  add_executable(
    bearing_intersection_calculator_test

    tests/BearingIntersectionCalculatorTest.cpp
    src/navigation/BearingIntersectionCalculator.cpp
    src/navigation/NavigationEngine.cpp
  )

  target_include_directories(
    bearing_intersection_calculator_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
  )

  target_compile_features(
    bearing_intersection_calculator_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME bearing_intersection_calculator
    COMMAND bearing_intersection_calculator_test
  )

  add_executable(
    bearing_fix_validation_test

    tests/BearingFixValidationTest.cpp
    src/task/SolutionValidator.cpp
    src/navigation/NavigationEngine.cpp
    src/navigation/CoordinateFormatter.cpp
  )

  target_include_directories(
    bearing_fix_validation_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    bearing_fix_validation_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    bearing_fix_validation_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME bearing_fix_validation
    COMMAND bearing_fix_validation_test
  )

  add_executable(
    task_session_output_consistency_test

    tests/TaskSessionOutputConsistencyTest.cpp

    src/task/TaskSession.cpp
    src/task/SolutionValidator.cpp
    src/task/TaskStepResolver.cpp
    src/task/DemoTaskFactory.cpp

    src/navigation/NavigationEngine.cpp
    src/navigation/magnetic/MagneticVariationResolver.cpp
    src/navigation/compass/CompassDeviationResolver.cpp
    src/navigation/course/CourseConversionSolver.cpp
    src/navigation/leeway/LeewayResolver.cpp
    src/navigation/CoordinateFormatter.cpp
    src/navigation/BearingIntersectionCalculator.cpp
  )

  target_sources(task_session_output_consistency_test PRIVATE src/task/JsonTaskLoader.cpp)
  target_link_libraries(task_session_output_consistency_test PRIVATE nlohmann_json::nlohmann_json)

  target_include_directories(
    task_session_output_consistency_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    task_session_output_consistency_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    task_session_output_consistency_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME task_session_output_consistency
    COMMAND task_session_output_consistency_test
  )



  add_executable(
    task_session_bearing_flow_test

    tests/TaskSessionBearingFlowTest.cpp

    src/task/TaskSession.cpp
    src/task/SolutionValidator.cpp
    src/task/TaskStepResolver.cpp
    src/task/DemoTaskFactory.cpp

    src/navigation/NavigationEngine.cpp
    src/navigation/magnetic/MagneticVariationResolver.cpp
    src/navigation/compass/CompassDeviationResolver.cpp
    src/navigation/course/CourseConversionSolver.cpp
    src/navigation/leeway/LeewayResolver.cpp
    src/navigation/CoordinateFormatter.cpp
    src/navigation/BearingIntersectionCalculator.cpp
  )

  target_sources(task_session_bearing_flow_test PRIVATE src/task/JsonTaskLoader.cpp)
  target_link_libraries(task_session_bearing_flow_test PRIVATE nlohmann_json::nlohmann_json)

  target_include_directories(
    task_session_bearing_flow_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    task_session_bearing_flow_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    task_session_bearing_flow_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME task_session_bearing_flow
    COMMAND task_session_bearing_flow_test
  )



  add_executable(
    navigation_value_solver_test

    tests/NavigationValueSolverTest.cpp
    src/taskcreator/navigation/NavigationValueSolver.cpp
    src/navigation/NavigationEngine.cpp
  )

  target_include_directories(
    navigation_value_solver_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
  )

  target_compile_features(
    navigation_value_solver_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME navigation_value_solver
    COMMAND navigation_value_solver_test
  )

  add_executable(
    coordinate_parser_test

    tests/CoordinateParserTest.cpp
    src/navigation/CoordinateParser.cpp
  )

  target_include_directories(
    coordinate_parser_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    coordinate_parser_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    coordinate_parser_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME coordinate_parser
    COMMAND coordinate_parser_test
  )

  add_executable(
    reference_solution_selection_test

    tests/ReferenceSolutionSelectionTest.cpp
    src/task/ReferenceSolutionSelection.cpp
  )

  target_include_directories(
    reference_solution_selection_test
    PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
      ${wxWidgets_INCLUDE_DIRS}
  )

  target_link_libraries(
    reference_solution_selection_test
    PRIVATE
      ${wxWidgets_LIBRARIES}
  )

  target_compile_features(
    reference_solution_selection_test
    PRIVATE
      cxx_std_17
  )

  add_test(
    NAME reference_solution_selection
    COMMAND reference_solution_selection_test
  )

  add_executable(demo_task_test
    tests/DemoTaskTest.cpp
    src/task/DemoTaskFactory.cpp
    src/task/JsonTaskLoader.cpp
    src/task/JsonTaskSerializer.cpp
    src/task/TaskStepResolver.cpp
    src/task/TaskSession.cpp
    src/task/SolutionValidator.cpp
    src/taskcreator/TaskDraftValidator.cpp
    src/navigation/NavigationEngine.cpp
    src/navigation/CoordinateFormatter.cpp
    src/navigation/BearingIntersectionCalculator.cpp
    src/navigation/course/CourseConversionSolver.cpp
    src/navigation/compass/CompassDeviationResolver.cpp
    src/navigation/leeway/LeewayResolver.cpp
    src/navigation/magnetic/MagneticVariationResolver.cpp
  )
  target_link_libraries(demo_task_test PRIVATE
    nlohmann_json::nlohmann_json ${wxWidgets_LIBRARIES})
  if(MSVC)
    target_compile_options(demo_task_test PRIVATE /utf-8)
  endif()
  add_test(NAME demo_task
    COMMAND demo_task_test "${AURORA_DEMO_FILE}")

endif()
