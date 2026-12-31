# Shell integration and test probes live outside the shared native engine.
file(GLOB_RECURSE scripts_in_engine "${CMAKE_CURRENT_LIST_DIR}/../src/native/*.js"
                                   "${CMAKE_CURRENT_LIST_DIR}/../src/native/*.mjs")
if(scripts_in_engine)
    message(FATAL_ERROR "Unexpected scripts in the animation engine: ${scripts_in_engine}")
endif()

# Check both hosts, including Studio even when there is no display available.
# Also cover the private shared engine; Windows links it into both executables.
set(binaries "${desktop}" "${studio}")
if(WIN32)
    set(forbidden "WebView2|webview2|libcef[.]dll|Qt[56]WebEngine")
    foreach(binary IN LISTS binaries)
        # PE imports are ASCII; a dynamically loaded DLL may use a wide path.
        file(STRINGS "${binary}" imports REGEX "${forbidden}" LIMIT_COUNT 1)
        file(STRINGS "${binary}" paths ENCODING UTF-16LE REGEX "${forbidden}" LIMIT_COUNT 1)
        if(imports OR paths)
            message(FATAL_ERROR "Unexpected browser runtime in ${binary}: ${imports}${paths}")
        endif()
    endforeach()
else()
    list(APPEND binaries "${engine}")
    foreach(binary IN LISTS binaries)
        execute_process(COMMAND ldd "${binary}" RESULT_VARIABLE status OUTPUT_VARIABLE dependencies)
        if(NOT status EQUAL 0 OR dependencies MATCHES "not found|lib(webkit|javascriptcore|cef|Qt[56]WebEngine)")
            message(FATAL_ERROR "Unexpected dependencies for ${binary}: ${dependencies}")
        endif()
    endforeach()
endif()

# A statically linked interpreter will not appear in the dynamic imports.
foreach(binary IN LISTS binaries)
    file(STRINGS "${binary}" scripts REGEX "[Qq]uick[Jj][Ss]|JS_NewRuntime|JS_Eval|function createRig[(]" LIMIT_COUNT 1)
    if(scripts)
        message(FATAL_ERROR "Unexpected script runtime in ${binary}: ${scripts}")
    endif()
endforeach()
