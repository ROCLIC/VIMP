# ROCLIC
cmake_minimum_required(VERSION 3.28)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION.txt" VIMP_VERSION LIMIT_COUNT 1)
project(VIMP VERSION ${VIMP_VERSION} LANGUAGES CXX)
configure_file(engine/core/version.hpp.in generated/vimp/version.hpp @ONLY)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "VIMP requires a 64-bit toolchain")
endif()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(config DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config} "${CMAKE_BINARY_DIR}/bin")
endforeach()
option(VIMP_BUILD_TESTS "Build automated tests" ON)
option(VIMP_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)
set(Protobuf_USE_STATIC_LIBS ON)
find_package(GameNetworkingSockets CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(EnTT CONFIG REQUIRED)
find_package(unofficial-lua CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(sol2 CONFIG REQUIRED)
find_path(MINIAUDIO_INCLUDE_DIR miniaudio.h REQUIRED)
find_package(Threads REQUIRED)
find_package(Opus CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
# ROCLIC

add_library(vimp_options INTERFACE)
target_include_directories(vimp_options INTERFACE "${PROJECT_SOURCE_DIR}" "${PROJECT_BINARY_DIR}/generated")
if(MSVC)
  target_compile_options(vimp_options INTERFACE /W4 /permissive- /utf-8)
  target_compile_definitions(vimp_options INTERFACE NOMINMAX WIN32_LEAN_AND_MEAN)
else()
  target_compile_options(vimp_options INTERFACE -Wall -Wextra -Wpedantic -Wconversion)
  if(VIMP_SANITIZERS AND NOT WIN32)
    target_compile_options(vimp_options INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(vimp_options INTERFACE -fsanitize=address,undefined)
  endif()
endif()
if(MINGW)
  target_link_options(vimp_options INTERFACE -static)
endif()
add_library(vimp_core engine/core/core.cpp engine/core/config.cpp engine/core/process_usage.cpp)
target_link_libraries(vimp_core PUBLIC vimp_options spdlog::spdlog PRIVATE nlohmann_json::nlohmann_json)
add_library(vimp_protocol engine/protocol/protocol.cpp)
target_link_libraries(vimp_protocol PUBLIC vimp_options)
add_library(vimp_networking engine/networking/runtime.cpp)
target_link_libraries(vimp_networking PUBLIC vimp_core vimp_protocol GameNetworkingSockets::static)
add_library(vimp_entities engine/entities/entity_store.cpp)
target_link_libraries(vimp_entities PUBLIC vimp_options EnTT::EnTT)
add_library(vimp_mock_adapter adapters/mock/mock_game_adapter.cpp adapters/mock/mock_scenario.cpp
  adapters/mock/server_provider.cpp)
add_library(vimp_server_provider ALIAS vimp_mock_adapter)
target_link_libraries(vimp_mock_adapter PUBLIC vimp_entities PRIVATE vimp_protocol)
add_library(vimp_synchronization engine/synchronization/positions.cpp
  engine/synchronization/interest.cpp
  engine/synchronization/interpolation.cpp engine/synchronization/motion.cpp
  engine/synchronization/world_assembly.cpp)
target_link_libraries(vimp_synchronization PUBLIC vimp_protocol)
add_library(vimp_server server/server.cpp server/join_tickets.cpp)
target_link_libraries(vimp_server PUBLIC vimp_networking PRIVATE vimp_synchronization OpenSSL::Crypto)
add_library(vimp_scripting engine/scripting/script_runtime.cpp)
target_link_libraries(vimp_scripting PUBLIC vimp_options PRIVATE unofficial::lua::lua sol2::sol2)
target_compile_definitions(vimp_scripting PRIVATE SOL_ALL_SAFETIES_ON=1)
add_library(vimp_resources engine/resources/resource_manager.cpp engine/resources/script_guard.cpp)
target_link_libraries(vimp_resources PUBLIC vimp_scripting PRIVATE OpenSSL::Crypto nlohmann_json::nlohmann_json)
option(VIMP_POSTGRES "Build PostgreSQL resource storage with libpq" OFF)
add_library(vimp_resource_database engine/resources/resource_database.cpp)
if(VIMP_POSTGRES)
  find_package(PostgreSQL REQUIRED)
  target_sources(vimp_resource_database PRIVATE engine/resources/postgres_storage.cpp)
  target_compile_definitions(vimp_resource_database PUBLIC VIMP_POSTGRES)
  target_link_libraries(vimp_resource_database PRIVATE PostgreSQL::PostgreSQL)
endif()
option(VIMP_MYSQL "Build MySQL and MariaDB resource storage with Connector/C" OFF)
if(VIMP_MYSQL)
  find_path(VIMP_CONNECTOR_INCLUDE mysql.h PATH_SUFFIXES mariadb REQUIRED)
  find_library(VIMP_CONNECTOR_LIBRARY NAMES mariadb libmariadb REQUIRED)
  target_sources(vimp_resource_database PRIVATE engine/resources/mysql_storage.cpp)
  target_compile_definitions(vimp_resource_database PUBLIC VIMP_MYSQL)
  target_include_directories(vimp_resource_database SYSTEM PRIVATE "${VIMP_CONNECTOR_INCLUDE}")
  target_link_libraries(vimp_resource_database PRIVATE "${VIMP_CONNECTOR_LIBRARY}")
endif()
target_link_libraries(vimp_resource_database PUBLIC vimp_options PRIVATE unofficial::sqlite3::sqlite3)
add_library(vimp_world_checkpoint server/world_checkpoint.cpp)
target_link_libraries(vimp_world_checkpoint PUBLIC vimp_options PRIVATE unofficial::sqlite3::sqlite3)
add_library(vimp_vehicle_store server/vehicle_position_store.cpp)
target_link_libraries(vimp_vehicle_store PUBLIC vimp_options PRIVATE unofficial::sqlite3::sqlite3)
add_library(vimp_audio engine/voice/device.cpp engine/voice/codec.cpp)
target_include_directories(vimp_audio SYSTEM PRIVATE "${MINIAUDIO_INCLUDE_DIR}")
target_link_libraries(vimp_audio PUBLIC vimp_options PRIVATE Opus::opus Threads::Threads ${CMAKE_DL_LIBS})
add_library(vimp_client client/client.cpp)
target_link_libraries(vimp_client PUBLIC vimp_audio vimp_networking vimp_synchronization)
add_executable(vimp-server server/main.cpp server/status_file.cpp)
target_link_libraries(vimp-server PRIVATE unofficial::sqlite3::sqlite3 vimp_server vimp_server_provider vimp_resources
  vimp_resource_database vimp_vehicle_store vimp_world_checkpoint nlohmann_json::nlohmann_json)
add_executable(vimp-client client/main.cpp client/console_input.cpp)
target_link_libraries(vimp-client PRIVATE vimp_client vimp_resources)
add_executable(vimp-resource sdk/resource_tool.cpp sdk/manifest_audit.cpp)
target_link_libraries(vimp-resource PRIVATE vimp_core unofficial::lua::lua OpenSSL::Crypto vimp_resources vimp_mock_adapter nlohmann_json::nlohmann_json)
install(TARGETS vimp-server vimp-client vimp-resource RUNTIME DESTINATION bin)
install(FILES LICENSE.md THIRD_PARTY.md THIRD_PARTY_NOTICES.md DESTINATION .)
install(FILES licenses/fonts/barlow-condensed-LICENSE.txt licenses/fonts/inter-LICENSE.txt
        DESTINATION licenses/fonts)
install(FILES cmake/vcpkg-ports/LICENSE.txt cmake/vcpkg-ports/README.md DESTINATION cmake/vcpkg-ports)
install(FILES cmake/vcpkg-ports/gamenetworkingsockets/portfile.cmake
              cmake/vcpkg-ports/gamenetworkingsockets/vcpkg.json
        DESTINATION cmake/vcpkg-ports/gamenetworkingsockets)
install(FILES docs/SCRIPTGUARD.md docs/SDK.md docs/RESOURCES.md docs/RESOURCE_SYSTEM.md docs/SCRIPTING.md
              docs/LUA_API.md DESTINATION docs)
install(DIRECTORY sdk/types sdk/editor DESTINATION sdk)
install(FILES sdk/scriptguard.py sdk/guard_authority.py sdk/guard_core.py sdk/guard-requirements.txt DESTINATION sdk)
install(FILES sdk/resource.schema.json sdk/roleplay_demo.py sdk/nui_preview.py sdk/resource_lab.py sdk/bundle.py sdk/repository.py sdk/distribute.py sdk/index.schema.json DESTINATION sdk)
install(FILES sdk/nui/bridge.js sdk/nui/windows.js sdk/nui/Window.cs sdk/nui/build_window.py DESTINATION sdk/nui)
install(DIRECTORY examples/roleplay examples/persistence DESTINATION examples)
install(DIRECTORY examples/nui DESTINATION examples)
install(DIRECTORY configs DESTINATION .)
install(DIRECTORY examples/scripts examples/resources examples/scenarios DESTINATION examples)
install(DIRECTORY services DESTINATION . FILES_MATCHING
  PATTERN "*.py" PATTERN "*.html" PATTERN "*.css" PATTERN "*.js" PATTERN "__pycache__" EXCLUDE)
if(WIN32)
  enable_language(RC)
  add_library(vimp-art OBJECT launcher/windows_art.rc)
  target_include_directories(vimp-art PRIVATE "${PROJECT_SOURCE_DIR}/launcher")
  set_property(SOURCE launcher/windows_art.rc APPEND PROPERTY OBJECT_DEPENDS "${PROJECT_SOURCE_DIR}/launcher/harbor.png")
  add_executable(vimp-launcher WIN32 launcher/windows_main.cpp launcher/windows_directory.cpp
    launcher/windows_desktop.cpp $<TARGET_OBJECTS:vimp-art>
    launcher/windows_bookmarks.cpp launcher/windows_update.cpp launcher/windows_roleplay.cpp)
  add_executable(vimp-release sdk/release_sign.cpp)
  target_link_libraries(vimp-release PRIVATE vimp_options OpenSSL::Crypto nlohmann_json::nlohmann_json crypt32)
  target_compile_definitions(vimp-launcher PRIVATE WINVER=0x0A00 _WIN32_WINNT=0x0A00)
  target_link_libraries(vimp-launcher PRIVATE vimp_core vimp_protocol nlohmann_json::nlohmann_json
    user32 gdi32 gdiplus shlwapi shell32 winhttp ole32 oleacc uuid oleaut32 comctl32 uiautomationcore OpenSSL::Crypto)
  install(TARGETS vimp-launcher RUNTIME DESTINATION bin)
  install(FILES scripts/Start-Puerto.cmd DESTINATION .)
endif()

if(VIMP_BUILD_TESTS)
  enable_testing()
  find_package(GTest CONFIG REQUIRED)
  add_library(vimp_protocol_cases OBJECT tests/protocol_tests.cpp tests/position_tests.cpp
    tests/world_assembly_tests.cpp)
  target_link_libraries(vimp_protocol_cases PRIVATE vimp_synchronization GTest::gtest)
  add_executable(vimp-protocol-tests $<TARGET_OBJECTS:vimp_protocol_cases>)
  target_link_libraries(vimp-protocol-tests PRIVATE vimp_synchronization GTest::gtest_main)
  add_test(NAME vimp-protocol-tests COMMAND vimp-protocol-tests
    --gtest_output=xml:${CMAKE_BINARY_DIR}/protocol-test-results.xml)
  set_tests_properties(vimp-protocol-tests PROPERTIES TIMEOUT 20)
  add_executable(vimp-audio-bench tests/audio_bench.cpp)
  target_link_libraries(vimp-audio-bench PRIVATE vimp_audio)
  add_executable(vimp-protocol-bench tests/protocol_bench.cpp)
  target_link_libraries(vimp-protocol-bench PRIVATE vimp_protocol)
  add_executable(vimp-state-properties tests/state_properties.cpp)
  target_link_libraries(vimp-state-properties PRIVATE vimp_synchronization)
  add_test(NAME vimp-state-properties COMMAND vimp-state-properties)
  set_tests_properties(vimp-state-properties PROPERTIES TIMEOUT 60)

  add_executable(vimp-wire-bench tests/wire_bench.cpp)
  target_link_libraries(vimp-wire-bench PRIVATE vimp_protocol)
  if(WIN32)
    target_link_libraries(vimp-wire-bench PRIVATE ws2_32)
  endif()
  add_test(NAME vimp-wire-bench COMMAND vimp-wire-bench --check)
  set_tests_properties(vimp-wire-bench PROPERTIES TIMEOUT 30)

  add_executable(vimp-entity-bench tests/entity_bench.cpp)
  target_link_libraries(vimp-entity-bench PRIVATE vimp_entities vimp_protocol vimp_mock_adapter)
  add_test(NAME vimp-entity-bench COMMAND vimp-entity-bench --check)

  add_executable(vimp-view-jobs tests/view_jobs.cpp)
  target_link_libraries(vimp-view-jobs PRIVATE vimp_synchronization Threads::Threads)
  add_test(NAME vimp-view-jobs COMMAND vimp-view-jobs --check)
  set_tests_properties(vimp-view-jobs PROPERTIES TIMEOUT 60)

  add_executable(vimp-interest-bench tests/interest_bench.cpp)
  target_link_libraries(vimp-interest-bench PRIVATE vimp_synchronization)

  add_executable(vimp-storage-tests tests/resource_database_tests.cpp)
  target_link_libraries(vimp-storage-tests PRIVATE vimp_resource_database GTest::gtest_main unofficial::sqlite3::sqlite3)
  add_test(NAME vimp-storage-tests COMMAND vimp-storage-tests
    --gtest_output=xml:${CMAKE_BINARY_DIR}/storage-test-results.xml)
  set_tests_properties(vimp-storage-tests PROPERTIES TIMEOUT 20)

  add_executable(vimp-tests tests/main.cpp tests/core_tests.cpp tests/network_tests.cpp
    tests/entity_tests.cpp tests/voice_tests.cpp tests/native_tests.cpp tests/script_tests.cpp tests/resource_tests.cpp
    tests/vehicle_position_store_tests.cpp $<TARGET_OBJECTS:vimp_protocol_cases>)
  target_link_libraries(vimp-tests PRIVATE vimp_server vimp_client vimp_mock_adapter vimp_synchronization
    vimp_resources vimp_vehicle_store vimp_world_checkpoint GTest::gtest nlohmann_json::nlohmann_json unofficial::sqlite3::sqlite3)
  target_compile_definitions(vimp-tests PRIVATE VIMP_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
  add_test(NAME vimp-tests COMMAND vimp-tests --gtest_output=xml:${CMAKE_BINARY_DIR}/test-results.xml)
  set_tests_properties(vimp-tests PROPERTIES TIMEOUT 90)
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  add_test(NAME vimp-install-provenance-smoke COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/install_provenance_smoke.py" --cmake "${CMAKE_COMMAND}"
    --build-dir "${CMAKE_BINARY_DIR}" --source-dir "${PROJECT_SOURCE_DIR}" --config "$<CONFIG>")
  set_tests_properties(vimp-install-provenance-smoke PROPERTIES TIMEOUT 20)
  add_test(NAME vimp-version-matrix COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/compatibility.py" "$<TARGET_FILE_DIR:vimp-server>")
  set_tests_properties(vimp-version-matrix PROPERTIES TIMEOUT 30)
  add_test(NAME vimp-network-evidence COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/network_evidence.py")
  set_tests_properties(vimp-network-evidence PROPERTIES TIMEOUT 15)
  add_test(NAME vimp-preview-contract COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/preview_contract.py")
  set_tests_properties(vimp-preview-contract PROPERTIES TIMEOUT 15)
  add_test(NAME vimp-cli-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/cli_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --config "${PROJECT_SOURCE_DIR}/configs/server.json"
    --resources "${PROJECT_SOURCE_DIR}/examples/resources" --interactive)
  set_tests_properties(vimp-cli-smoke PROPERTIES TIMEOUT 25)
  add_test(NAME vimp-sdk-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/sdk_smoke.py"
    --tool "$<TARGET_FILE:vimp-resource>" --schema "${PROJECT_SOURCE_DIR}/sdk/resource.schema.json"
    --version "${VIMP_VERSION}")
  add_test(NAME vimp-sdk-quickstart COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/sdk_quickstart.py" "$<TARGET_FILE:vimp-resource>")
  add_test(NAME vimp-repository-smoke COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/repository_smoke.py" --tool "$<TARGET_FILE:vimp-resource>")
  set_tests_properties(vimp-repository-smoke PROPERTIES TIMEOUT 100)
  add_test(NAME vimp-resource-lab COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/resource_lab.py" --tool "$<TARGET_FILE:vimp-resource>")
  set_tests_properties(vimp-resource-lab PROPERTIES TIMEOUT 45)
  add_test(NAME vimp-sdk-reference COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/lua_reference.py" --tool "$<TARGET_FILE:vimp-resource>")
  set_tests_properties(vimp-sdk-smoke PROPERTIES TIMEOUT 20)
  find_program(VIMP_PREVIEW_BROWSER NAMES msedge chrome google-chrome chromium
    PATHS "C:/Program Files (x86)/Microsoft/Edge/Application" "C:/Program Files/Google/Chrome/Application")
  if(VIMP_PREVIEW_BROWSER)
    add_test(NAME vimp-nui-preview-smoke COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/nui_preview_smoke.py"
      --tool "$<TARGET_FILE:vimp-resource>" --browser "${VIMP_PREVIEW_BROWSER}")
    if(EXISTS "${PROJECT_SOURCE_DIR}/sdk/nui/node_modules/typescript/bin/tsc")
      add_test(NAME vimp-nui-types-smoke COMMAND "${Python3_EXECUTABLE}" -B
        "${PROJECT_SOURCE_DIR}/tests/nui_types_smoke.py"
        --tool "$<TARGET_FILE:vimp-resource>" --browser "${VIMP_PREVIEW_BROWSER}")
      set_tests_properties(vimp-nui-types-smoke PROPERTIES TIMEOUT 120)
    endif()
    add_test(NAME vimp-nui-bridge-smoke COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/nui_bridge_smoke.py"
      --tool "$<TARGET_FILE:vimp-resource>" --browser "${VIMP_PREVIEW_BROWSER}")
    set_tests_properties(vimp-nui-bridge-smoke PROPERTIES TIMEOUT 60)
    add_test(NAME vimp-nui-demo-smoke COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/nui_demo_smoke.py"
      --tool "$<TARGET_FILE:vimp-resource>" --browser "${VIMP_PREVIEW_BROWSER}")
    set_tests_properties(vimp-nui-demo-smoke PROPERTIES TIMEOUT 45)
    set_tests_properties(vimp-nui-preview-smoke PROPERTIES TIMEOUT 45)
  endif()
  add_test(NAME vimp-migrated-resource-smoke COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/migrated_resource_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-migrated-resource-smoke PROPERTIES TIMEOUT 25)
  add_test(NAME vimp-resource-profile-smoke COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/resource_profile_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>"
    --scenario "${PROJECT_SOURCE_DIR}/examples/scenarios/harbor")
  set_tests_properties(vimp-resource-profile-smoke PROPERTIES TIMEOUT 18)
  add_test(NAME vimp-resource-slow-reader COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/resource_profile_smoke.py"
    --slow-reader --bin-dir "$<TARGET_FILE_DIR:vimp-server>"
    --scenario "${PROJECT_SOURCE_DIR}/examples/scenarios/harbor")
  set_tests_properties(vimp-resource-slow-reader PROPERTIES TIMEOUT 18)
  add_test(NAME vimp-resource-failure-smoke COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/resource_profile_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --inject-failure
    --scenario "${PROJECT_SOURCE_DIR}/examples/scenarios/harbor")
  set_tests_properties(vimp-resource-failure-smoke PROPERTIES TIMEOUT 18)
  add_test(NAME vimp-resource-storage-smoke COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/resource_storage_smoke.py" --bin-dir "$<TARGET_FILE_DIR:vimp-server>")
  set_tests_properties(vimp-resource-storage-smoke PROPERTIES TIMEOUT 22)
  add_test(NAME vimp-lua-matrix COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/lua_matrix.py" --bin-dir "$<TARGET_FILE_DIR:vimp-server>")
  set_tests_properties(vimp-lua-matrix PROPERTIES TIMEOUT 60)
  add_test(NAME vimp-roleplay-accounts COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/roleplay_accounts.py" --bin-dir "$<TARGET_FILE_DIR:vimp-server>")
  set_tests_properties(vimp-roleplay-accounts PROPERTIES TIMEOUT 100)
  add_test(NAME vimp-receipt-capacity COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/receipt_capacity.py" --bin-dir "$<TARGET_FILE_DIR:vimp-server>")
  set_tests_properties(vimp-receipt-capacity PROPERTIES TIMEOUT 120)
  add_test(NAME vimp-roleplay-smoke COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/roleplay_smoke.py" --bin-dir "$<TARGET_FILE_DIR:vimp-server>")
  set_tests_properties(vimp-roleplay-smoke PROPERTIES TIMEOUT 180)

  add_test(NAME vimp-vehicle-fleet-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/vehicle_fleet_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-vehicle-fleet-smoke PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-vehicle-seating-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/vehicle_seating_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-vehicle-seating-smoke PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-load-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/load_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-load-smoke PROPERTIES TIMEOUT 30)
  add_executable(vimp-inspect tests/inspect_world.cpp)
  target_link_libraries(vimp-inspect PRIVATE vimp_client vimp_server vimp_mock_adapter
    vimp_synchronization nlohmann_json::nlohmann_json)
  add_test(NAME vimp-inspect COMMAND vimp-inspect --check)
  set_tests_properties(vimp-inspect PROPERTIES TIMEOUT 35)

  add_executable(vimp-scenario tests/scenario_lab.cpp)
  target_link_libraries(vimp-scenario PRIVATE vimp_client vimp_server vimp_mock_adapter
    vimp_resources nlohmann_json::nlohmann_json)
  add_test(NAME vimp-transport-conditions COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/transport_conditions.py" "$<TARGET_FILE_DIR:vimp-server>")
  set_tests_properties(vimp-transport-conditions PROPERTIES TIMEOUT 30)
  add_test(NAME vimp-scenario-smoke COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/scenario_smoke.py" "$<TARGET_FILE:vimp-scenario>" "${CMAKE_BINARY_DIR}/scenario.json")
  set_tests_properties(vimp-scenario-smoke PROPERTIES TIMEOUT 75)
  add_executable(vimp-load-bots tests/load_bots.cpp)
  target_link_libraries(vimp-load-bots PRIVATE vimp_client vimp_server vimp_mock_adapter vimp_scripting nlohmann_json::nlohmann_json)
  add_test(NAME vimp-scale-smoke COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/scale_smoke.py" "$<TARGET_FILE:vimp-load-bots>")
  set_tests_properties(vimp-scale-smoke PROPERTIES TIMEOUT 90)
  add_test(NAME vimp-load-bots COMMAND vimp-load-bots --bots 500)
  set_tests_properties(vimp-load-bots PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-load-zones COMMAND vimp-load-bots --bots 16 --zones-radius 6 --hold-ms 2000)
  set_tests_properties(vimp-load-zones PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-load-dedicated COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/load_dedicated.py"
    --server "$<TARGET_FILE:vimp-server>" --bots-tool "$<TARGET_FILE:vimp-load-bots>"
    --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-load-dedicated PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-dedicated-tick-profile COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/load_dedicated.py" --server "$<TARGET_FILE:vimp-server>"
    --bots-tool "$<TARGET_FILE:vimp-load-bots>" --config "${PROJECT_SOURCE_DIR}/examples/scenarios/harbor/server.json"
    --resources "${PROJECT_SOURCE_DIR}/examples/scenarios/harbor/resources"
    --tick-profile --require-lifetime --require-peak --publish-status --disconnect paced --world demo)
  set_tests_properties(vimp-dedicated-tick-profile PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-dedicated-adaptive-tick COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/load_dedicated.py" --server "$<TARGET_FILE:vimp-server>"
    --bots-tool "$<TARGET_FILE:vimp-load-bots>" --config "${PROJECT_SOURCE_DIR}/configs/server.json"
    --tick-profile --require-lifetime --require-peak --idle-tick-rate 10 --disconnect paced)
  set_tests_properties(vimp-dedicated-adaptive-tick PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-directory-contract COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/directory_contract.py"
    --services "${PROJECT_SOURCE_DIR}/services")
  set_tests_properties(vimp-directory-contract PROPERTIES TIMEOUT 25)
  add_test(NAME vimp-directory-capacity COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/directory_capacity.py" --services "${PROJECT_SOURCE_DIR}/services")
  set_tests_properties(vimp-directory-capacity PROPERTIES TIMEOUT 60)
  add_test(NAME vimp-directory-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/directory_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --services "${PROJECT_SOURCE_DIR}/services"
    --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-directory-smoke PROPERTIES TIMEOUT 30)
  option(VIMP_PANEL_BROWSER_TEST "Run the Playwright operator journey" OFF)
  if(VIMP_PANEL_BROWSER_TEST)
    set(VIMP_PANEL_BROWSER "" CACHE FILEPATH "Optional Chromium executable for Playwright")
    set(panel_browser_options)
    if(VIMP_PANEL_BROWSER)
      list(APPEND panel_browser_options --browser "${VIMP_PANEL_BROWSER}")
    endif()
    add_test(NAME vimp-sdk-editor COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/sdk_editor.py" --tool "$<TARGET_FILE:vimp-resource>"
      --editor "${PROJECT_SOURCE_DIR}/sdk/editor/index.html" ${panel_browser_options})
    set_tests_properties(vimp-sdk-editor PROPERTIES TIMEOUT 60)
    add_test(NAME vimp-inspector-browser COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/inspector_browser.py" --bin-dir "$<TARGET_FILE_DIR:vimp-server>" ${panel_browser_options})
    set_tests_properties(vimp-inspector-browser PROPERTIES TIMEOUT 70)
    add_test(NAME vimp-nui-live-smoke COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/roleplay_accounts.py" --live-ui
      --bin-dir "$<TARGET_FILE_DIR:vimp-server>" ${panel_browser_options})
    set_tests_properties(vimp-nui-live-smoke PROPERTIES TIMEOUT 90)
    add_test(NAME vimp-panel-browser COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/panel_browser.py" --bin-dir "$<TARGET_FILE_DIR:vimp-server>" ${panel_browser_options})
    set_tests_properties(vimp-panel-browser PROPERTIES TIMEOUT 180)
  endif()
  foreach(panel_case IN ITEMS lifecycle contention concurrent rejection)
    add_test(NAME vimp-panel-${panel_case} COMMAND "${Python3_EXECUTABLE}" -B
      "${PROJECT_SOURCE_DIR}/tests/panel_commands.py" "$<TARGET_FILE_DIR:vimp-server>" "${panel_case}")
    set_tests_properties(vimp-panel-${panel_case} PROPERTIES TIMEOUT 35)
  endforeach()
  add_test(NAME vimp-panel-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/panel_smoke.py"
    --services "${PROJECT_SOURCE_DIR}/services")
  set_tests_properties(vimp-panel-smoke PROPERTIES TIMEOUT 20)
  add_test(NAME vimp-managed-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/managed_smoke.py"
    --services "${PROJECT_SOURCE_DIR}/services" --bin-dir "$<TARGET_FILE_DIR:vimp-server>"
    --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-managed-smoke PROPERTIES TIMEOUT 35)
  add_test(NAME vimp-invite-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/invite_smoke.py"
    --bin-dir "$<TARGET_FILE_DIR:vimp-server>" --services "${PROJECT_SOURCE_DIR}/services"
    --config "${PROJECT_SOURCE_DIR}/configs/server.json")
  set_tests_properties(vimp-invite-smoke PROPERTIES TIMEOUT 25)
  if(WIN32)
    set(VIMP_WEBVIEW2_PACKAGE "" CACHE FILEPATH "Local Microsoft.Web.WebView2 1.0.4402.50 package for native window tests")
    if(VIMP_WEBVIEW2_PACKAGE)
      add_test(NAME vimp-nui-native-window COMMAND "${Python3_EXECUTABLE}" -B
        "${PROJECT_SOURCE_DIR}/tests/nui_native_window.py"
        --package "${VIMP_WEBVIEW2_PACKAGE}" --bin-dir "$<TARGET_FILE_DIR:vimp-client>")
      set_tests_properties(vimp-nui-native-window PROPERTIES TIMEOUT 100)
    endif()
    add_test(NAME vimp-launcher-update COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/launcher_update.py"
      --bin-dir "$<TARGET_FILE_DIR:vimp-launcher>")
    set_tests_properties(vimp-launcher-update PROPERTIES TIMEOUT 100)
    add_test(NAME vimp-launcher-connect COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/launcher_connect.py"
      --bin-dir "$<TARGET_FILE_DIR:vimp-launcher>")
    set_tests_properties(vimp-launcher-connect PROPERTIES TIMEOUT 35)
    add_test(NAME vimp-launcher-account COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/launcher_account.py"
      --bin-dir "$<TARGET_FILE_DIR:vimp-launcher>" --services "${PROJECT_SOURCE_DIR}/services")
    set_tests_properties(vimp-launcher-account PROPERTIES TIMEOUT 35)
    add_test(NAME vimp-launcher-smoke COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/launcher_smoke.py"
      --bin-dir "$<TARGET_FILE_DIR:vimp-launcher>" --config "${PROJECT_SOURCE_DIR}/configs/server.json"
      --services "${PROJECT_SOURCE_DIR}/services")
    set_tests_properties(vimp-launcher-smoke PROPERTIES TIMEOUT 25)
  endif()
endif()
# ROCLIC
