add_executable(face_processor_test
    test_face_processor.cpp
    "${PROJECT_SOURCE_DIR}/face_processor.cpp"
    "${PROJECT_SOURCE_DIR}/face_processor.h"
)
target_include_directories(face_processor_test PRIVATE
    "${PROJECT_SOURCE_DIR}"
    ${OpenCV_INCLUDE_DIRS}
)
target_link_libraries(face_processor_test PRIVATE ${OpenCV_LIBS})

if(MSVC)
    target_compile_options(face_processor_test PRIVATE /W4 /permissive-)
else()
    target_compile_options(face_processor_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME person_name_validation COMMAND face_processor_test)
