add_library(cryptohpc_core INTERFACE)

# Exposes src/ so includes like <cryptohpc/cryptoint.hpp> work everywhere
target_include_directories(cryptohpc_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_compile_features(cryptohpc_core INTERFACE cxx_std_20)