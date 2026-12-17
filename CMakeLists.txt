cmake_minimum_required(VERSION 3.16)
project(DeliveryPuno LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(DeliveryPuno
    main.cpp
    MainWindow.cpp MainWindow.h
    LoginDialog.cpp LoginDialog.h
    RegistroDialog.cpp RegistroDialog.h
    MapWidget.cpp MapWidget.h
    DeliveryController.cpp DeliveryController.h
    DatabaseManager.cpp DatabaseManager.h
    Ubicacion.h Vehiculo.h Tienda.h Producto.h Cliente.h
    Repartidor.h ItemOrden.h Orden.h
)
target_link_libraries(DeliveryPuno PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql)
