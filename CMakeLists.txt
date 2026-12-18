cmake_minimum_required(VERSION 3.20)
project(AshenVow VERSION 0.5.0 LANGUAGES CXX)
option(ASHEN_TESTS_ONLY "Build the combat suite without the renderer or SDK" OFF)

# CMake 3.20 can misread the two nonbreaking spaces in French cl.exe output.
if(MSVC AND CMAKE_CXX_CL_SHOWINCLUDES_PREFIX MATCHES "^Remarque.*inclusion du fichier")
    set(CMAKE_CL_SHOWINCLUDES_PREFIX "Remarque : inclusion du fichier : ")
endif()

enable_testing()
add_executable(CombatTests tests/combat_tests.cpp tests/studio_tests.cpp src/studio_playback.cpp src/locomotion.cpp src/posture.cpp src/combat.cpp src/motion.cpp src/journey.cpp src/descent.cpp src/powers.cpp src/opponents.cpp src/rituals.cpp src/archive.cpp)
target_compile_features(CombatTests PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(CombatTests PRIVATE /utf-8 /EHsc)
endif()
add_test(NAME battle COMMAND CombatTests)
add_test(NAME studio COMMAND CombatTests --studio)
add_executable(LoopTests tests/gif_tests.cpp src/studio_gif.cpp src/studio_review.cpp)
target_compile_features(LoopTests PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(LoopTests PRIVATE /utf-8 /EHsc)
endif()
add_test(NAME loops COMMAND LoopTests)
if(ASHEN_TESTS_ONLY)
    return()
endif()

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "The game requires Windows x64 and MSVC. Use -DASHEN_TESTS_ONLY=ON for combat tests.")
endif()
enable_language(RC)
string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
# Ninja can regenerate the project outside the environment used by Build.bat.
if(DEFINED ENV{WICKED_HOME})
    set(WICKED_HOME "$ENV{WICKED_HOME}" CACHE PATH "Prebuilt Wicked Engine root" FORCE)
elseif(NOT WICKED_HOME)
    set(WICKED_HOME "$ENV{USERPROFILE}/tools/WickedEngine" CACHE PATH "Prebuilt Wicked Engine root")
endif()
file(TO_CMAKE_PATH "${WICKED_HOME}/source" ENGINE)
set(LIB "${ENGINE}/build/WickedEngine")
set(OUT "${CMAKE_CURRENT_SOURCE_DIR}/bin")
if(NOT EXISTS "${LIB}/WickedEngine.lib")
    message(FATAL_ERROR "WICKED_HOME must contain the local prebuilt release. Use Build.bat.")
endif()
file(GLOB GAME_SRC CONFIGURE_DEPENDS src/*.cpp src/*.rc)
add_executable(AshenVow WIN32 ${GAME_SRC})
set_target_properties(AshenVow PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${OUT}")
add_library(AshenEngine INTERFACE)
target_include_directories(AshenEngine SYSTEM INTERFACE "${ENGINE}/WickedEngine")
target_compile_features(AshenEngine INTERFACE cxx_std_17)
target_compile_definitions(AshenEngine INTERFACE JPH_DEBUG_RENDERER UNICODE WICKED_CMAKE_BUILD WIN32=1
    _HAS_EXCEPTIONS=0 _UNICODE _WINDOWS _XM_AVX_INTRINSICS_ _XM_F16C_INTRINSICS_
    _XM_FMA3_INTRINSICS_ _XM_SSE4_INTRINSICS_ NOMINMAX WIN32_LEAN_AND_MEAN
    ASHEN_MAJOR=${PROJECT_VERSION_MAJOR} ASHEN_MINOR=${PROJECT_VERSION_MINOR} ASHEN_PATCH=${PROJECT_VERSION_PATCH}
    ASHEN_VERSION_TEXT="${PROJECT_VERSION}"
    WE_SHADER_DIR="${ENGINE}/WickedEngine/shaders/")
target_compile_options(AshenEngine INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/W3;/EHsc-;/GR-;/permissive->")
target_precompile_headers(AshenVow PRIVATE <WickedEngine.h>)
# Use the glTF parser shipped with Wicked. Only this translation unit needs the Editor headers.
set_source_files_properties(src/glb.cpp PROPERTIES COMPILE_OPTIONS "/bigobj" INCLUDE_DIRECTORIES "${ENGINE}/Editor")
target_link_libraries(AshenVow PRIVATE AshenEngine shell32)
target_link_libraries(AshenEngine INTERFACE "${LIB}/WickedEngine.lib" "${LIB}/Jolt.lib"
    "${LIB}/LUA/LUA.lib" "${LIB}/Utility/Utility.lib" Xinput9_1_0)
file(MAKE_DIRECTORY "${OUT}/shaders")
set(TEMPLATE_SHADERS "${ENGINE}/build/Samples/Template_Windows/shaders")
if(IS_DIRECTORY "${TEMPLATE_SHADERS}")
    file(COPY "${TEMPLATE_SHADERS}/" DESTINATION "${OUT}/shaders" FILES_MATCHING PATTERN "*.cso")
endif()
configure_file("${LIB}/dxcompiler.dll" "${OUT}/dxcompiler.dll" COPYONLY)
configure_file("assets/art/oath.png" "${OUT}/splash_screen.png" COPYONLY)

# Opt-in only. Normal game builds consume the checked-in native scene. The
# authoring target uses the GLB importer from this exact Editor checkout.
if(EXISTS "${ENGINE}/Editor/ModelImporter_GLTF.cpp")
    set(BAKE_DIR "${CMAKE_BINARY_DIR}/hero-export")
    add_executable(HeroBaker EXCLUDE_FROM_ALL tools/bake_hero.cpp "${ENGINE}/Editor/ModelImporter_GLTF.cpp")
    set_target_properties(HeroBaker PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${BAKE_DIR}")
    target_include_directories(HeroBaker SYSTEM PRIVATE "${ENGINE}/Editor")
    target_link_libraries(HeroBaker PRIVATE AshenEngine)
    target_compile_options(HeroBaker PRIVATE /bigobj)
    target_compile_definitions(HeroBaker PRIVATE ASHEN_SHADER_CACHE="${OUT}/shaders/")
    add_custom_target(BakeHero
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${OUT}/dxcompiler.dll" .
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/characters/hero/character_all_anims.glb" .
        COMMAND "$<TARGET_FILE:HeroBaker>"
        COMMAND "$<TARGET_FILE:HeroBaker>" --verify
        WORKING_DIRECTORY "${BAKE_DIR}"
        DEPENDS HeroBaker VERBATIM)
endif()
