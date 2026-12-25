cmake_minimum_required(VERSION 4.2)

project(ProjectJHBackend VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "ProjectJH backend requires Windows and MSVC.")
endif()

find_package(Protobuf CONFIG REQUIRED)

add_library(jh_backend_options INTERFACE)
# 빌드 설정은 C++17로 유지하고 직접 작성하는 코드는 C++11 범위로 제한한다.
target_compile_features(jh_backend_options INTERFACE cxx_std_17)
set(CMAKE_CXX_EXTENSIONS OFF)
target_compile_definitions(jh_backend_options INTERFACE WIN32_LEAN_AND_MEAN NOMINMAX)
# Compile both source text and narrow string literals as UTF-8.
target_compile_options(jh_backend_options INTERFACE /W4 /permissive- /utf-8)

add_library(jh_backend_core STATIC
    Core/Lock.h
    Core/Lock.cpp
    Core/DeadLockProfiler.h
    Core/DeadLockProfiler.cpp
    Core/LockQueue.h
    Core/GlobalQueue.h
    Core/GlobalQueue.cpp
    Core/Job.h
    Core/Job.cpp
    Core/JobQueue.h
    Core/JobQueue.cpp
    Core/JobTimer.h
    Core/JobTimer.cpp
    Core/Allocator.cpp
    Core/Allocator.h
    Core/Memory.cpp
    Core/Memory.h
    Core/MemoryPool.cpp
    Core/MemoryPool.h
    Core/ObjectPool.h
    Core/Types.h
    Core/CoreMacro.h
    Core/CoreTLS.cpp
    Core/CoreTLS.h
    Core/ThreadManager.cpp
    Core/ThreadManager.h
    Core/Container.h
    Core/IocpCore.cpp
    Core/IocpCore.h
    Core/IocpEvent.cpp
    Core/IocpEvent.h
    Core/Listener.cpp
    Core/Listener.h
    Core/NetAddress.cpp
    Core/NetAddress.h
    Core/RecvBuffer.cpp
    Core/RecvBuffer.h
    Core/SendBuffer.cpp
    Core/SendBuffer.h
    Core/Service.cpp
    Core/Service.h
    Core/Session.cpp
    Core/Session.h
    Core/SocketUtils.cpp
    Core/SocketUtils.h
    Core/StatusCode.cpp
    Core/StatusCode.h
    Core/CoreGlobal.cpp
    Core/CoreGlobal.h
    Core/Logger.cpp
    Core/Logger.h
    Core/WinsockRuntime.cpp
    Core/WinsockRuntime.h
    Protocol/TextPacket.h
    Protocol/TextPacket.cpp
)
# 공유 프로토콜 원본을 Core의 Protocol 필터에 표시한다.
set(backend_protocol_files
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Protocol.proto"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Enum.proto"
    "${CMAKE_CURRENT_SOURCE_DIR}/Protocol/Struct.proto"
)
target_sources(jh_backend_core PRIVATE ${backend_protocol_files})
set_source_files_properties(${backend_protocol_files} PROPERTIES HEADER_FILE_ONLY TRUE)
source_group("Protocol" FILES ${backend_protocol_files})

# 생성 파일은 빌드 폴더에 두고 공통 Core에서 한 번 컴파일한다.
set(backend_protocol_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/generated/Protocol")
set(backend_protocol_generated_files)
foreach(protocol_file IN LISTS backend_protocol_files)
    get_filename_component(protocol_name "${protocol_file}" NAME_WE)
    list(APPEND backend_protocol_generated_files
        "${backend_protocol_generated_dir}/${protocol_name}.pb.h"
        "${backend_protocol_generated_dir}/${protocol_name}.pb.cc"
    )
endforeach()

add_custom_command(
    OUTPUT ${backend_protocol_generated_files}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${backend_protocol_generated_dir}"
    COMMAND protobuf::protoc
        "--cpp_out=${backend_protocol_generated_dir}"
        "--proto_path=${CMAKE_CURRENT_SOURCE_DIR}/Protocol"
        ${backend_protocol_files}
    DEPENDS ${backend_protocol_files} protobuf::protoc
    COMMENT "Generating C++ protocol sources"
    VERBATIM
)

target_sources(jh_backend_core PRIVATE ${backend_protocol_generated_files})
set_source_files_properties(${backend_protocol_generated_files} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
source_group("Protocol\\Generated" FILES ${backend_protocol_generated_files})
target_include_directories(jh_backend_core PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/generated")

target_include_directories(jh_backend_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(jh_backend_core PUBLIC jh_backend_options protobuf::libprotobuf PRIVATE ws2_32 shell32)

add_executable(jh_backend_server Server/Main.cpp Server/TextServerSession.h Server/TextServerSession.cpp)
target_link_libraries(jh_backend_server PRIVATE jh_backend_core)

add_executable(jh_backend_test_client TestClient/Main.cpp TestClient/TextClientSession.h TestClient/TextClientSession.cpp)
target_link_libraries(jh_backend_test_client PRIVATE jh_backend_core)

foreach(backend_target IN ITEMS jh_backend_core jh_backend_server jh_backend_test_client)
    target_precompile_headers(${backend_target} PRIVATE Core/Pch.h)
endforeach()

include(CTest)
if(BUILD_TESTING)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ProtobufSmokeTests.cpp"
        AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ProtobufSmoke.proto")
        add_executable(jh_backend_protobuf_tests Tests/ProtobufSmokeTests.cpp)
        target_link_libraries(jh_backend_protobuf_tests PRIVATE jh_backend_core)
        target_include_directories(jh_backend_protobuf_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
        protobuf_generate(TARGET jh_backend_protobuf_tests LANGUAGE cpp PROTOS Tests/ProtobufSmoke.proto)
        add_test(NAME backend_protobuf COMMAND jh_backend_protobuf_tests)
        set_tests_properties(backend_protobuf PROPERTIES TIMEOUT 10)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/SessionIoTests.cpp")
        add_executable(jh_backend_session_io_tests Tests/SessionIoTests.cpp)
        target_link_libraries(jh_backend_session_io_tests PRIVATE jh_backend_core)
        add_test(NAME backend_session_io COMMAND jh_backend_session_io_tests)
        set_tests_properties(backend_session_io PROPERTIES TIMEOUT 60)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/JobSystemTests.cpp")
        add_executable(jh_backend_job_tests Tests/JobSystemTests.cpp)
        target_link_libraries(jh_backend_job_tests PRIVATE jh_backend_core)
        add_test(NAME backend_job_system COMMAND jh_backend_job_tests)
        set_tests_properties(backend_job_system PROPERTIES TIMEOUT 30)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ObjectPoolTests.cpp")
        add_executable(jh_backend_object_pool_tests Tests/ObjectPoolTests.cpp)
        target_link_libraries(jh_backend_object_pool_tests PRIVATE jh_backend_core)
        add_test(NAME backend_object_pool COMMAND jh_backend_object_pool_tests)
        set_tests_properties(backend_object_pool PROPERTIES TIMEOUT 30)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/SendBufferTests.cpp")
        add_executable(jh_backend_send_buffer_tests Tests/SendBufferTests.cpp)
        target_link_libraries(jh_backend_send_buffer_tests PRIVATE jh_backend_core)
        add_test(NAME backend_send_buffer COMMAND jh_backend_send_buffer_tests)
        set_tests_properties(backend_send_buffer PROPERTIES TIMEOUT 30)
    endif()
    # 로컬 테스트 소스는 Git에 포함하지 않는다.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/CoreMacroTests.cpp")
        add_executable(jh_backend_macro_tests Tests/CoreMacroTests.cpp)
        target_link_libraries(jh_backend_macro_tests PRIVATE jh_backend_options)
        target_include_directories(jh_backend_macro_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME backend_core_macro COMMAND jh_backend_macro_tests)
        set_tests_properties(backend_core_macro PROPERTIES TIMEOUT 10)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ThreadManagerTests.cpp")
        add_executable(jh_backend_thread_tests Tests/ThreadManagerTests.cpp)
        target_link_libraries(jh_backend_thread_tests PRIVATE jh_backend_core)
        add_test(NAME backend_thread_manager COMMAND jh_backend_thread_tests)
        set_tests_properties(backend_thread_manager PROPERTIES TIMEOUT 15)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/AllocationIntegrationTests.cpp")
        add_executable(jh_backend_allocation_integration_tests Tests/AllocationIntegrationTests.cpp)
        target_link_libraries(jh_backend_allocation_integration_tests PRIVATE jh_backend_core)
        add_test(NAME backend_allocation_integration COMMAND jh_backend_allocation_integration_tests)
        set_tests_properties(backend_allocation_integration PROPERTIES TIMEOUT 30)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ContainerAllocatorTests.cpp")
        add_executable(jh_backend_container_tests Tests/ContainerAllocatorTests.cpp)
        target_link_libraries(jh_backend_container_tests PRIVATE jh_backend_core)
        add_test(NAME backend_container_allocator COMMAND jh_backend_container_tests)
        set_tests_properties(backend_container_allocator PROPERTIES TIMEOUT 60)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/MemoryTests.cpp")
        add_executable(jh_backend_memory_tests Tests/MemoryTests.cpp)
        target_link_libraries(jh_backend_memory_tests PRIVATE jh_backend_core)
        add_test(NAME backend_memory COMMAND jh_backend_memory_tests)
        set_tests_properties(backend_memory PROPERTIES TIMEOUT 60)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ServiceCapacityTests.cpp")
        add_executable(jh_backend_service_capacity_tests Tests/ServiceCapacityTests.cpp)
        target_link_libraries(jh_backend_service_capacity_tests PRIVATE jh_backend_core)
        add_test(NAME backend_service_capacity COMMAND jh_backend_service_capacity_tests)
        set_tests_properties(backend_service_capacity PROPERTIES TIMEOUT 15)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ServiceTests.cpp")
        add_executable(jh_backend_service_tests Tests/ServiceTests.cpp)
        target_link_libraries(jh_backend_service_tests PRIVATE jh_backend_core)
        add_test(NAME backend_service COMMAND jh_backend_service_tests)
        set_tests_properties(backend_service PROPERTIES TIMEOUT 15)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/IocpCoreTests.cpp")
        add_executable(jh_backend_iocp_tests Tests/IocpCoreTests.cpp)
        target_link_libraries(jh_backend_iocp_tests PRIVATE jh_backend_core)
        add_test(NAME backend_iocp_core COMMAND jh_backend_iocp_tests)
        set_tests_properties(backend_iocp_core PROPERTIES TIMEOUT 15)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/NetworkTests.cpp")
        add_executable(jh_backend_network_tests Tests/NetworkTests.cpp)
        target_link_libraries(jh_backend_network_tests PRIVATE jh_backend_core)
        add_test(NAME backend_network_basics COMMAND jh_backend_network_tests)
        set_tests_properties(backend_network_basics PROPERTIES TIMEOUT 15)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/LoggerTests.cpp"
        AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Tests/LoggerCaller.cpp")
        add_executable(jh_backend_logger_tests Tests/LoggerTests.cpp Tests/LoggerCaller.cpp)
        target_link_libraries(jh_backend_logger_tests PRIVATE jh_backend_core)
        add_test(NAME backend_logger COMMAND jh_backend_logger_tests)
        set_tests_properties(backend_logger PROPERTIES TIMEOUT 30)
    endif()
    # 서버·클라이언트는 상시 Dispatch 루프를 실행하므로 단순 종료 검사를 등록하지 않는다.
endif()
