cmake_minimum_required(VERSION 3.20)
project(DukanPro)

# 1. Use Modern C++20 (Crucial for future-proofing)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 2. Load Qt Modules
# Widgets = GUI
# Sql = Database
# Network = Email/SMS API connections
# PrintSupport = Printing Invoices
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Network PrintSupport)

# 3. Include our source folders
include_directories(
        src
        src/db
        src/ui
        src/models
        src/utils
)

# 4. Define the Executable
add_executable(DukanPro
        src/main.cpp
        src/db/DatabaseManager.cpp
        src/db/DatabaseManager.h
        src/db/Schema.h
        src/db/Schema.h
        src/db/DatabaseManager.cpp
        src/db/DatabaseManager.h
)

# 5. Link Libraries
target_link_libraries(DukanPro PRIVATE
        Qt6::Widgets
        Qt6::Sql
        Qt6::Network
        Qt6::PrintSupport
)