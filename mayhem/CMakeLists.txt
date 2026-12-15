# Mayhem build of the whole of libxrpl (src/libxrpl, every module) + fuzz harnesses /
# upstream's full gtest runner (src/tests/libxrpl). Upstream's top-level CMake also builds
# xrpld, whose gRPC/protobuf code (and the Conan targets for them) libxrpl does not use, so
# this file builds libxrpl directly against Debian packages and the pinned dependencies
# prebuilt under /opt/toolchains/deps (see mayhem/Dockerfile). RocksDB is off, which
# upstream supports (its `rocksdb` option; RocksDBFactory.cpp is #if XRPL_ROCKSDB_AVAILABLE).
cmake_minimum_required(VERSION 3.25)
project(xrpl_mayhem C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(XRPL_FUZZ "Build fuzz harnesses (else the unit-test runner)" ON)
set(XRPL_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(DEPS /opt/toolchains/deps)

find_package(Boost 1.88 REQUIRED COMPONENTS filesystem thread chrono container date_time json program_options regex)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

file(GLOB_RECURSE XRPL_SOURCES CONFIGURE_DEPENDS ${XRPL_ROOT}/src/libxrpl/*.cpp)

add_library(xrpl_core STATIC ${XRPL_SOURCES})
target_include_directories(xrpl_core SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/compat)
target_compile_options(xrpl_core PUBLIC
  "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/containers_ranges.h")
target_include_directories(xrpl_core PUBLIC ${XRPL_ROOT}/include ${XRPL_ROOT}/src/libxrpl
  ${DEPS}/ed25519-2015.03/include ${DEPS}/secp256k1-0.8.0/include ${DEPS}/mpt-crypto-1.0.5/include ${DEPS}/nudb-2.0.9/include ${DEPS}/soci-4.1.4/include)
target_compile_definitions(xrpl_core PUBLIC
  BOOST_ASIO_DISABLE_HANDLER_TYPE_REQUIREMENTS BOOST_ASIO_USE_TS_EXECUTOR_AS_DEFAULT
  BOOST_CONTAINER_FWD_BAD_DEQUE HAS_UNCAUGHT_EXCEPTIONS=1
  BOOST_BEAST_ALLOW_DEPRECATED BOOST_FILESYSTEM_DEPRECATED
  OPENSSL_SUPPRESS_DEPRECATED)
set_source_files_properties(${XRPL_ROOT}/src/libxrpl/git/Git.cpp PROPERTIES
  COMPILE_DEFINITIONS "GIT_COMMIT_HASH=\"mayhem\";GIT_BUILD_BRANCH=\"mayhem\"")
set_source_files_properties(${XRPL_ROOT}/src/libxrpl/protocol/BuildInfo.cpp PROPERTIES
  COMPILE_DEFINITIONS "XRPLD_VERSION=\"3.2.0-b0+mayhem\"")
target_link_libraries(xrpl_core PUBLIC
  ${DEPS}/mpt-crypto-1.0.5/lib/libmpt-crypto.a
  ${DEPS}/secp256k1-0.8.0/lib/libsecp256k1.a
  ${DEPS}/ed25519-2015.03/lib/libed25519.a
  ${DEPS}/soci-4.1.4/lib/libsoci_sqlite3.a ${DEPS}/soci-4.1.4/lib/libsoci_core.a sqlite3 ${CMAKE_DL_LIBS}
  Boost::filesystem Boost::thread Boost::chrono Boost::container Boost::date_time
  Boost::json Boost::program_options Boost::regex
  OpenSSL::SSL OpenSSL::Crypto xxhash lz4 Threads::Threads)

if(XRPL_FUZZ)
  set(LSAN_OFF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/lsan_off.cc CACHE FILEPATH "LSan-off hook")
  add_library(lsan_off OBJECT ${LSAN_OFF_SRC})
  add_library(standalone_main OBJECT $ENV{STANDALONE_FUZZ_MAIN})
  set_source_files_properties($ENV{STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)
  separate_arguments(FUZZ_ENGINE UNIX_COMMAND "$ENV{LIB_FUZZING_ENGINE}")
  file(GLOB HARNESSES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/harnesses/*.cpp)
  foreach(h IN LISTS HARNESSES)
    get_filename_component(n ${h} NAME_WE)
    add_executable(${n} ${h} $<TARGET_OBJECTS:lsan_off>)
    target_compile_options(${n} PRIVATE ${FUZZ_ENGINE})
    target_link_options(${n} PRIVATE ${FUZZ_ENGINE})
    target_link_libraries(${n} PRIVATE xrpl_core)
    add_executable(${n}-standalone ${h} $<TARGET_OBJECTS:lsan_off> $<TARGET_OBJECTS:standalone_main>)
    target_link_libraries(${n}-standalone PRIVATE xrpl_core)
  endforeach()
else()
  find_package(GTest REQUIRED)
  set(T ${XRPL_ROOT}/src/tests/libxrpl)
  # Every module upstream's src/tests/libxrpl/CMakeLists.txt lists, plus the CSF
  # helpers the consensus tests use.
  set(TEST_MODULES basics beast consensus core crypto json ledger nodestore peerfinder
      protocol rdb resource shamap tx protocol_autogen server net)
  set(TEST_SOURCES "")
  foreach(m IN LISTS TEST_MODULES)
    file(GLOB_RECURSE s CONFIGURE_DEPENDS ${T}/${m}/*.cpp)
    list(APPEND TEST_SOURCES ${s})
  endforeach()
  file(GLOB_RECURSE CSF_SOURCES CONFIGURE_DEPENDS ${T}/csf/*.cpp)
  # Excluded, as upstream does without its `rust` option: the Rust interop tests
  # (they include cxxbridge headers generated from the crates).
  list(FILTER TEST_SOURCES EXCLUDE REGEX "/Rust[^/]*\\.cpp$")
  add_executable(xrpl_tests ${T}/main.cpp ${T}/helpers/Account.cpp ${T}/helpers/TestSink.cpp
    ${T}/helpers/TxTest.cpp ${TEST_SOURCES} ${CSF_SOURCES})
  target_include_directories(xrpl_tests PRIVATE ${T})
  target_link_libraries(xrpl_tests PRIVATE GTest::gtest GTest::gmock xrpl_core)
endif()
