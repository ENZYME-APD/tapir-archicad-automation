function (SetGlobalCompilerDefinitions acVersion)

    if (WIN32)
        add_definitions (-DUNICODE -D_UNICODE -D_ITERATOR_DEBUG_LEVEL=0)
        set (CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL PARENT_SCOPE)
    else ()
        add_definitions (-Dmacintosh=1)
        if (${acVersion} GREATER_EQUAL 26)
            set (CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)
        endif ()
    endif ()
    add_definitions (-DACExtension)

endfunction ()

function (SetCompilerOptions target acVersion)

    if (${acVersion} LESS 27)
        target_compile_features (${target} PUBLIC cxx_std_14)
    elseif (${acVersion} LESS 29)
        target_compile_features (${target} PUBLIC cxx_std_17)
    else ()
        target_compile_features (${target} PUBLIC cxx_std_20)
    endif ()
    target_compile_options (${target} PUBLIC "$<$<CONFIG:Debug>:-DDEBUG>")
    if (WIN32)
        target_compile_options (${target} PUBLIC /W4 /WX
            /Zc:wchar_t-
            /wd4499
            /EHsc
            -D_CRT_SECURE_NO_WARNINGS
        )
        if (CMAKE_GENERATOR MATCHES "^Visual Studio")
            # Compile the .cpp files in parallel, as Xcode does: MSBuild builds one at a time without
            # it. Ninja (the build check's compiler cache) runs them in parallel itself.
            target_compile_options (${target} PUBLIC /MP)
        endif ()
    else ()
        target_compile_options (${target} PUBLIC -Wall -Wextra -Werror
            -fvisibility=hidden
            -Wno-multichar
            -Wno-ctor-dtor-privacy
            -Wno-invalid-offsetof
            -Wno-ignored-qualifiers
            -Wno-reorder
            -Wno-overloaded-virtual
            -Wno-unused-parameter
            -Wno-unused-value
            -Wno-unused-private-field
            -Wno-deprecated
            -Wno-unknown-pragmas
            -Wno-missing-braces
            -Wno-missing-field-initializers
            -Wno-non-c-typedef-for-linkage
            -Wno-uninitialized-const-reference
            -Wno-shorten-64-to-32
            -Wno-sign-compare
            -Wno-switch
        )
        if (${acVersion} LESS_EQUAL "24")
            target_compile_options (${target} PUBLIC -Wno-non-c-typedef-for-linkage)
        endif ()
    endif ()

endfunction ()

function (LinkGSLibrariesToProject target acVersion devKitDir)

    if (WIN32)
        if (${acVersion} LESS 27)
            target_link_libraries (${target}
                "${devKitDir}/Lib/Win/ACAP_STAT.lib"
            )
        else ()
            target_link_libraries (${target}
                "${devKitDir}/Lib/ACAP_STAT.lib"
            )
        endif ()
    else ()
        find_library (CocoaFramework Cocoa)
        # CGEventSourceKeyState, the mouse event counter and GetFrontProcess of SystemInput.cpp (#2193)
        find_library (ApplicationServicesFramework ApplicationServices)
        if (${acVersion} LESS 27)
            target_link_libraries (${target}
                "${devKitDir}/Lib/Mactel/libACAP_STAT.a"
                ${CocoaFramework}
                ${ApplicationServicesFramework}
            )
        else ()
            target_link_libraries (${target}
                "${devKitDir}/Lib/libACAP_STAT.a"
                ${CocoaFramework}
                ${ApplicationServicesFramework}
            )
        endif ()
    endif ()

    file (GLOB ModuleFolders ${devKitDir}/Modules/*)
    target_include_directories (${target} SYSTEM PUBLIC ${ModuleFolders})
    if (WIN32)
        file (GLOB LibFilesInFolder ${devKitDir}/Modules/*/*/*.lib)
        target_link_libraries (${target} ${LibFilesInFolder})
    else ()
        file (GLOB LibFilesInFolder
            ${devKitDir}/Frameworks/*.framework
            ${devKitDir}/Frameworks/*.dylib
        )
        target_link_libraries (${target} ${LibFilesInFolder})
    endif ()

endfunction ()

function (GenerateAddOnProject target acVersion devKitDir addOnName addOnSourcesFolder addOnResourcesFolder addOnLanguage)

    find_package (Python COMPONENTS Interpreter)

    set (ResourceObjectsDir ${CMAKE_BINARY_DIR}/ResourceObjects)
    set (ResourceStampFile "${ResourceObjectsDir}/AddOnResources.stamp")

    file (GLOB AddOnImageFiles CONFIGURE_DEPENDS
        ${addOnResourcesFolder}/RFIX/Images/*.svg
    )
    file (GLOB AddOnSchemaFiles CONFIGURE_DEPENDS
        ${addOnResourcesFolder}/RFIX/Images/*.json
    )
    # The built-in scripts, which CompileResources.py packs into the 'FILE' resource ID_BUILTIN_SCRIPTS_FILE
    # (PackBuiltInScripts.py): a changed script compiles the resources again.
    get_filename_component (BuiltInScriptsFolder "${CMAKE_CURRENT_LIST_DIR}/../builtin-scripts" ABSOLUTE)
    file (GLOB_RECURSE AddOnBuiltInScriptFiles CONFIGURE_DEPENDS
        ${BuiltInScriptsFolder}/*.py
        ${BuiltInScriptsFolder}/*.md
    )
    if (WIN32)
        file (GLOB AddOnResourceFiles CONFIGURE_DEPENDS
            ${addOnResourcesFolder}/R${addOnLanguage}/*.grc
            ${addOnResourcesFolder}/RFIX/*.grc
            ${addOnResourcesFolder}/RFIX.win/*.rc2
            ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/*.py
        )
    else ()
        file (GLOB AddOnResourceFiles CONFIGURE_DEPENDS
            ${addOnResourcesFolder}/R${addOnLanguage}/*.grc
            ${addOnResourcesFolder}/RFIX/*.grc
            ${addOnResourcesFolder}/RFIX.mac/*.plist
            ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/*.py
        )
    endif ()

    get_filename_component (AddOnSourcesFolderAbsolute "${CMAKE_CURRENT_LIST_DIR}/${addOnSourcesFolder}" ABSOLUTE)
    get_filename_component (AddOnResourcesFolderAbsolute "${CMAKE_CURRENT_LIST_DIR}/${addOnResourcesFolder}" ABSOLUTE)

    # The add-on's version (ADDON_VERSION), for the Windows VERSIONINFO that
    # CompileResources.py writes and the macOS CFBundleShortVersionString. The
    # Tapir Installer shows the installed version from them.
    set (AddOnVersionFile "${AddOnSourcesFolderAbsolute}/AddOnVersion.hpp")
    set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AddOnVersionFile}")
    file (STRINGS "${AddOnVersionFile}" addOnVersionLine REGEX "^#define ADDON_VERSION ")
    string (REGEX REPLACE "^#define ADDON_VERSION \"([0-9]+\\.[0-9]+\\.[0-9]+)\".*$" "\\1" addOnVersion "${addOnVersionLine}")
    if (NOT addOnVersion MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
        message (FATAL_ERROR "ADDON_VERSION \"MAJOR.MINOR.PATCH\" was not found in ${AddOnVersionFile}")
    endif ()
    # A beta carries its number too, "3.1.1-beta.10962", as its release is named, so the installer
    # tells it from the release of its version and from another beta.
    if (ADDON_BETA_BUILD)
        string (APPEND addOnVersion "-beta.${ADDON_BETA_BUILD}")
    endif ()

    if (WIN32)
        add_custom_command (
            OUTPUT ${ResourceStampFile}
            DEPENDS ${AddOnResourceFiles} ${AddOnImageFiles} ${AddOnSchemaFiles} ${AddOnVersionFile} ${AddOnBuiltInScriptFiles}
            COMMENT "Compiling resources..."
            COMMAND ${CMAKE_COMMAND} -E make_directory "${ResourceObjectsDir}"
            COMMAND ${Python_EXECUTABLE} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/CompileResources.py" "${addOnLanguage}" "${acVersion}" "${devKitDir}" "${AddOnSourcesFolderAbsolute}" "${AddOnResourcesFolderAbsolute}" "${ResourceObjectsDir}" "${ResourceObjectsDir}/${addOnName}.res" "--version=${addOnVersion}"
            COMMAND ${CMAKE_COMMAND} -E touch ${ResourceStampFile}
        )
    else ()
        add_custom_command (
            OUTPUT ${ResourceStampFile}
            DEPENDS ${AddOnResourceFiles} ${AddOnImageFiles} ${AddOnSchemaFiles} ${AddOnBuiltInScriptFiles}
            COMMENT "Compiling resources..."
            COMMAND ${CMAKE_COMMAND} -E make_directory "${ResourceObjectsDir}"
            COMMAND ${Python_EXECUTABLE} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/CompileResources.py" "${addOnLanguage}" "${acVersion}" "${devKitDir}" "${AddOnSourcesFolderAbsolute}" "${AddOnResourcesFolderAbsolute}" "${ResourceObjectsDir}" "${CMAKE_BINARY_DIR}/$<CONFIG>/${addOnName}.bundle/Contents/Resources"
            COMMAND ${CMAKE_COMMAND} -E copy "${devKitDir}/Inc/PkgInfo" "${CMAKE_BINARY_DIR}/$<CONFIG>/${addOnName}.bundle/Contents/PkgInfo"
            COMMAND ${CMAKE_COMMAND} -E touch ${ResourceStampFile}
        )
    endif ()

    file (GLOB_RECURSE AddOnHeaderFiles CONFIGURE_DEPENDS
        ${addOnSourcesFolder}/*.h
        ${addOnSourcesFolder}/*.hpp
    )
    file (GLOB_RECURSE AddOnSourceFiles CONFIGURE_DEPENDS
        ${addOnSourcesFolder}/*.c
        ${addOnSourcesFolder}/*.cpp
    )
    set (
        AddOnFiles
        ${AddOnHeaderFiles}
        ${AddOnSourceFiles}
        ${AddOnImageFiles}
        ${AddOnSchemaFiles}
        ${AddOnResourceFiles}
        ${ResourceStampFile}
    )

    source_group ("Sources" FILES ${AddOnHeaderFiles} ${AddOnSourceFiles})
    source_group ("Images" FILES ${AddOnImageFiles})
    source_group ("Images" FILES ${AddOnSchemaFiles})
    source_group ("Resources" FILES ${AddOnResourceFiles})
    if (WIN32)
        add_library (${target} SHARED ${AddOnFiles})
    else ()
        add_library (${target} MODULE ${AddOnFiles})
    endif ()

    # A precompiled header of the Archicad API (APIEnvir.h, then ACAPinc.h and the GS headers it pulls
    # in): every source file parsed them again, which was most of the compile time of the small ones.
    # Only DevKit headers, which do not change between commits, so the header never goes stale.
    target_precompile_headers (${target} PRIVATE
        "${AddOnSourcesFolderAbsolute}/APIEnvir.h"
        <ACAPinc.h>
    )
    # SystemInput.cpp asks the operating system for key presses and clicks with windows.h or the macOS
    # ApplicationServices headers alone, which define names the GS headers use too (#2193).
    set_source_files_properties ("${AddOnSourcesFolderAbsolute}/SystemInput.cpp" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

    set_target_properties (${target} PROPERTIES OUTPUT_NAME ${addOnName})
    # The git commit the add-on is built from (ADDON_BUILD_COMMIT), shown in the About dialog so
    # a pull request's build can be told from a release. Read on every build, not only when the
    # project is generated, so a rebuild never shows an older commit. The same header has the
    # number of a beta build (ADDON_BETA_BUILD), so only the file that shows it is compiled again.
    find_package (Git QUIET)
    set (AddOnBuildCommitDir "${CMAKE_BINARY_DIR}/BuildCommit")
    add_custom_target (${target}BuildCommit
        COMMAND ${CMAKE_COMMAND} "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}" "-DSOURCE_DIR=${AddOnSourcesFolderAbsolute}" "-DBETA_BUILD=${ADDON_BETA_BUILD}" "-DOUTPUT_FILE=${AddOnBuildCommitDir}/AddOnBuildCommit.hpp" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/WriteAddOnBuildCommit.cmake"
        BYPRODUCTS "${AddOnBuildCommitDir}/AddOnBuildCommit.hpp"
        COMMENT "Reading the build commit..."
        VERBATIM
    )
    add_dependencies (${target} ${target}BuildCommit)
    target_include_directories (${target} PRIVATE "${AddOnBuildCommitDir}")

    if (WIN32)
        set_target_properties (${target} PROPERTIES SUFFIX ".apx")
        set_target_properties (${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_$<CONFIG> "${CMAKE_BINARY_DIR}/$<CONFIG>")
        target_link_options (${target} PUBLIC "${ResourceObjectsDir}/${addOnName}.res")
        target_link_options (${target} PUBLIC /export:GetExportedFuncAddrs,@1 /export:SetImportedFuncAddrs,@2)
    else ()
        # Prepare various variables for the Info.plist
        string(TOLOWER "${addOnName}" lowerAddOnName)
        string(REGEX REPLACE "[ _]" "-" addOnNameIdentifier "${lowerAddOnName}")
        string(TIMESTAMP copyright "Copyright © Enzyme APD, %Y")
        # BE on the safe side; load the info from an existing framework
        file(READ "${devKitDir}/Frameworks/GSRoot.framework/Versions/A/Resources/Info.plist" plist_content NEWLINE_CONSUME)
        string(REGEX REPLACE ".*GSBuildNum[^0-9]+([0-9]+).*" "\\1" gsBuildNum "${plist_content}")
        string(REGEX REPLACE ".*LSMinimumSystemVersion[^0-9]+([0-9\.]+).*" "\\1" lsMinimumSystemVersion "${plist_content}")

        set(MACOSX_BUNDLE_EXECUTABLE_NAME ${addOnName})
        set(MACOSX_BUNDLE_INFO_STRING ${addOnName})
        set(MACOSX_BUNDLE_GUI_IDENTIFIER com.enzyme.${addOnNameIdentifier})
        set(MACOSX_BUNDLE_LONG_VERSION_STRING ${copyright})
        set(MACOSX_BUNDLE_BUNDLE_NAME ${addOnName})
        set(MACOSX_BUNDLE_SHORT_VERSION_STRING ${addOnVersion})
        set(MACOSX_BUNDLE_BUNDLE_VERSION ${acVersion}.0.0.${gsBuildNum})
        set(MACOSX_BUNDLE_COPYRIGHT ${copyright})
        set(MINIMUM_SYSTEM_VERSION "${lsMinimumSystemVersion}")

        # Configure the Info.plist file
        configure_file(
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/AddOnInfo.plist.in"
            "${CMAKE_BINARY_DIR}/AddOnInfo.plist"
            @ONLY
        )
        set_target_properties(${target} PROPERTIES
            BUNDLE TRUE
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_BINARY_DIR}/AddOnInfo.plist"

            # Align parameters for Xcode and in Info.plist to avoid warnings
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER com.enzyme.${addOnNameIdentifier}
            XCODE_ATTRIBUTE_MACOSX_DEPLOYMENT_TARGET ${lsMinimumSystemVersion}

            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
        )
        # The Xcode attribute above sets the oldest macOS for Xcode builds only; Ninja builds
        # (the build check's compiler cache) get it as a compiler and linker option.
        if (NOT CMAKE_GENERATOR STREQUAL "Xcode")
            target_compile_options (${target} PRIVATE -mmacosx-version-min=${lsMinimumSystemVersion})
            target_link_options (${target} PRIVATE -mmacosx-version-min=${lsMinimumSystemVersion})
            # No build time in the precompiled header, so ccache can reuse what was compiled with it.
            target_compile_options (${target} PRIVATE "SHELL:-Xclang -fno-pch-timestamp")
            # Xcode signs the bundle ad hoc ("Sign to Run Locally"); do the same.
            add_custom_command (TARGET ${target} POST_BUILD
                COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:${target}>"
                VERBATIM
            )
        endif ()
    endif ()

    target_include_directories (${target} SYSTEM PUBLIC ${devKitDir}/Inc)
    target_include_directories (${target} PUBLIC ${addOnSourcesFolder})

    LinkGSLibrariesToProject (${target} ${acVersion} ${devKitDir})

    set_source_files_properties (${AddOnSourceFiles} PROPERTIES LANGUAGE CXX)
    SetCompilerOptions (${target} ${acVersion})

endfunction ()
