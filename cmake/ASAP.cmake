set(ASAP_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../3rdparty/asap")

add_library(asap_lib STATIC "${ASAP_SOURCE_DIR}/asap.c" "${ASAP_SOURCE_DIR}/asap-stdio.c")
add_library(ASAP::ASAP ALIAS asap_lib)

target_compile_features(asap_lib PRIVATE c_std_99)
target_include_directories(asap_lib PUBLIC "${ASAP_SOURCE_DIR}")
set_target_properties(
    asap_lib
    PROPERTIES AUTOMOC OFF AUTOUIC OFF C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON
)
