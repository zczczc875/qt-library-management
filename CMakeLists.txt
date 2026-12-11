cmake_minimum_required(VERSION 3.21)

project(QtLibraryCatalog LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Test)

# 测试与演示共用的建表脚本（正式版本由 3 号的 db/schema.sql 提供）。
set(CATALOG_SCHEMA_FILE "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/schema_contract.sql")

add_library(catalog_core STATIC
    src/common/session.cpp
    src/catalog/book_service.cpp
    src/catalog/book_dialog.cpp
    src/catalog/admin_catalog_page.cpp
    src/catalog/admin_loan_page.cpp
)

target_include_directories(catalog_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(catalog_core PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Sql)

enable_testing()

add_executable(tst_catalog tests/tst_catalog.cpp)
target_link_libraries(tst_catalog PRIVATE catalog_core Qt6::Test)
target_compile_definitions(tst_catalog PRIVATE CATALOG_SCHEMA_FILE="${CATALOG_SCHEMA_FILE}")
add_test(NAME catalog_service COMMAND tst_catalog)

add_executable(tst_catalog_ui tests/tst_catalog_ui.cpp)
target_link_libraries(tst_catalog_ui PRIVATE catalog_core Qt6::Test)
target_compile_definitions(tst_catalog_ui PRIVATE CATALOG_SCHEMA_FILE="${CATALOG_SCHEMA_FILE}")
add_test(NAME catalog_ui COMMAND tst_catalog_ui)

foreach(test_name catalog_service catalog_ui)
    set_tests_properties(${test_name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

add_executable(catalog_demo tests/demo_app/main.cpp)
target_link_libraries(catalog_demo PRIVATE catalog_core)
target_compile_definitions(catalog_demo PRIVATE CATALOG_SCHEMA_FILE="${CATALOG_SCHEMA_FILE}")
