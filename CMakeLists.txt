cmake_minimum_required(VERSION 3.14)

project(tg_bot_concurrency LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core REQUIRED)
find_package(Boost REQUIRED COMPONENTS system)
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)
find_package(Threads REQUIRED)

find_library(TG_BOT_LIB TgBot)
if (NOT TG_BOT_LIB)
    message(FATAL_ERROR "TgBot lib not found")
endif()

add_executable(tg_bot_concurrency
  main.cpp
  randombot.h
  randombot.cpp
  randomgenerator.h
  randomgenerator.cpp
  longpollworker.h
  longpollworker.cpp
)
target_link_libraries(tg_bot_concurrency
    Qt${QT_VERSION_MAJOR}::Core
    ${TG_BOT_LIB}
    Boost::system
    OpenSSL::SSL
    CURL::libcurl
    Threads::Threads
)
