add_executable(frame_app
    main.cpp
)

target_link_libraries(frame_app
    PRIVATE
        frame_core
)