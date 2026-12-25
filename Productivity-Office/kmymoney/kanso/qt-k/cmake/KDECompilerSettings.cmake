# Included after KMyMoney forces C++14. The Qt stand-in headers need C++17.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Nested export headers are included from other targets. Upstream lists the
# parent binary dirs only.
if(DEFINED CMAKE_BINARY_DIR)
  include_directories(
    ${CMAKE_BINARY_DIR}/kmymoney/plugins/onlinetasks/interfaces
    ${CMAKE_BINARY_DIR}/kmymoney/plugins/csv/import/core
    ${CMAKE_BINARY_DIR}/kmymoney/mymoney/payeeidentifier)
endif()

function(kde_enable_exceptions)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    add_compile_options(-fexceptions)
  endif()
endfunction()
