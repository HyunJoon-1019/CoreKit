add_executable(CoreKitVerification
    # Core utilities
    ResultTest.cpp
    TimeUtilTest.cpp
    StringUtilTest.cpp
    JsonUtilTest.cpp
    # Threading
    ThreadPoolTest.cpp
    ThreadTest.cpp
    # System
    SystemTest.cpp
    SystemMonitorTest.cpp
    ProcessManagerTest.cpp
    # Network ??TCP
    NetworkTest.cpp
    TCPServerFramingTest.cpp
    TCPReconnectTest.cpp
    # Network ??UDP / WebSocket / FTP / IPC
    UDPTest.cpp
    WSClientTest.cpp
    WSServerTest.cpp
    FTPTest.cpp
    IPCTest.cpp
    HTTPClientTest.cpp
    # Network - Mail
    SMTPClientTest.cpp
    SMTPServerTest.cpp
    MailServerTest.cpp
    # Memory
    MemoryPoolTest.cpp
    # Security / Crypto
    AES256Test.cpp
    # Resilience
    CircuitBreakerTest.cpp
    MetricsCollectorTest.cpp
    # Config / Logging / Watchdog
    ConfigLoggerTest.cpp
    NTPWatchdogTest.cpp
    main.cpp
)

# ?? GoogleTest via FetchContent ??????????????????????????????????????????????
# ThirdParty ?ъ쟾 鍮뚮뱶 gtest.lib ????뚯뒪?먯꽌 吏곸젒 鍮뚮뱶 ??MSVC 踰꾩쟾/CRT 遺덉씪移?諛⑹?
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
    GIT_SHALLOW    TRUE
)
# gtest install() ?몄텧??鍮꾪솢?깊솕?섏뿬 ?꾨줈?앺듃 ?ㅼ튂? 異⑸룎 諛⑹?
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
# MSVC: gtest媛 ?꾨줈?앺듃? ?숈씪??/MD CRT瑜??ъ슜?섎룄濡?媛뺤젣 (LNK2038 諛⑹?)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# MSVC: ?꾩뿭 add_compile_definitions(GTEST_INTERNAL_HAS_STRING_VIEW=0)媛
# gtest ?대? ?뺤쓽? 異⑸룎??C4005 寃쎄퀬瑜??쇱쑝?듬땲????gtest ?寃잛뿉?쒕쭔 ?듭젣
if(MSVC)
    foreach(_gt_target gtest gtest_main gmock gmock_main)
        if(TARGET ${_gt_target})
            target_compile_options(${_gt_target} PRIVATE /wd4005)
        endif()
    endforeach()
endif()

target_include_directories(CoreKitVerification PRIVATE
    "${CMAKE_SOURCE_DIR}/CoreKit/include"
    "${THIRDPARTY_INC_DIR}"
)

if(MSVC)
    target_compile_options(CoreKitVerification PRIVATE /utf-8)
    target_link_options(CoreKitVerification PRIVATE /NODEFAULTLIB:LIBCMT)
endif()

target_link_libraries(CoreKitVerification PRIVATE
    CoreKit
    GTest::gtest
    GTest::gtest_main
)

# ?? GTest discovery ????????????????????????????????????????????????????????
# PRE_TEST: test list is collected at ctest runtime (not at build time),
# which avoids DLL-not-found errors when the test binary is first built.
include(GoogleTest)
gtest_discover_tests(CoreKitVerification
    DISCOVERY_MODE PRE_TEST
)

# ?? Python C-ABI test (runs only when COREKIT_EXPORT_C_ABI=ON) ????????????
# test_corekit_c_api.py validates the CoreKitC.dll C-ABI export layer.
find_package(Python3 QUIET COMPONENTS Interpreter)

if(Python3_FOUND AND COREKIT_EXPORT_C_ABI)
    set(PYTHON_TEST_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/test_corekit_c_api.py")
    # Debug DLL has _D suffix (CoreKitC_D.dll); Release has no suffix (CoreKitC.dll).
    set(CABI_DLL_PATH
        "${CMAKE_SOURCE_DIR}/Output/${OS_OUT_DIR}/$<UPPER_CASE:$<CONFIG>>/bin/CoreKitC$<$<CONFIG:Debug>:_D>.dll")

    # Ensure CoreKitC.dll is built before running the Python test.
    add_dependencies(CoreKitVerification CoreKitC)

    add_custom_command(TARGET CoreKitVerification POST_BUILD
        COMMAND ${Python3_EXECUTABLE} "${PYTHON_TEST_SCRIPT}" "${CABI_DLL_PATH}"
        COMMENT "Running C-ABI Python test (test_corekit_c_api.py)..."
        VERBATIM
    )
    message(STATUS "CoreKit: Python C-ABI test enabled after build.")
else()
    if(NOT Python3_FOUND)
        message(STATUS "CoreKit: Python3 not found -- skipping test_corekit_c_api.py")
    endif()
    if(NOT COREKIT_EXPORT_C_ABI)
        message(STATUS "CoreKit: COREKIT_EXPORT_C_ABI=OFF -- skipping test_corekit_c_api.py (use -DCOREKIT_EXPORT_C_ABI=ON to enable)")
    endif()
endif()
