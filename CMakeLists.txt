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
        src/db/Backup.cpp
        src/db/DatabaseManager.cpp
        src/db/DatabaseManager.h
        src/db/Schema.h
        src/db/Schema.h
        src/db/DatabaseManager.cpp
        src/db/DatabaseManager.h
        src/ui/login/LoginDialog.cpp
        src/ui/login/LoginDialog.h
        src/ui/dashboard/Dashboard.cpp
        src/ui/dashboard/Dashboard.h
        src/ui/inventory/InventoryWidget.cpp
        src/ui/inventory/InventoryWidget.h
        src/ui/inventory/AddProductDialog.cpp
        src/ui/inventory/AddProductDialog.h
        src/ui/pos/PosWidget.cpp
        src/ui/pos/PosWidget.h
        src/ui/pos/QuantityDialog.cpp
        src/ui/pos/QuantityDialog.h
        src/ui/pos/AddCustomerDialog.cpp
        src/ui/pos/AddCustomerDialog.h
        src/ui/pos/SelectCustomerDialog.cpp
        src/ui/pos/SelectCustomerDialog.h
        src/ui/pos/PaymentDialog.cpp
        src/ui/pos/PaymentDialog.h
        src/ui/inventory/CustomerWidget.cpp
        src/ui/inventory/CustomerWidget.h
        src/ui/settings/SettingsWidget.cpp
        src/ui/settings/SettingsWidget.h
        src/ui/inventory/CustomerHistoryDialog.cpp
        src/ui/inventory/CustomerHistoryDialog.h
)

# 5. Link Libraries
target_link_libraries(DukanPro PRIVATE
        Qt6::Widgets
        Qt6::Sql
        Qt6::Network
        Qt6::PrintSupport
        Qt6::Core
)
include(CTest)
if(BUILD_TESTING)
    add_executable(CheckoutTest tests/CheckoutTest.cpp src/db/Backup.cpp src/ui/pos/PaymentDialog.cpp)
    target_link_libraries(CheckoutTest PRIVATE Qt6::Widgets Qt6::Sql)
    add_test(NAME CheckoutAndRecovery COMMAND CheckoutTest -platform offscreen)
    set_tests_properties(CheckoutAndRecovery PROPERTIES TIMEOUT 15)
endif()
